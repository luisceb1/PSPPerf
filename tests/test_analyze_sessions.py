import hashlib
import json
import tempfile
import unittest
from pathlib import Path
from tools.analyze import FIELDS, WORK, CHECK, REQUIRED, AUDIO, OPTIONAL
from tools.archive_session import archive
from tools.analyze_sessions import aggregate

class MultiSessionTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root=Path(self.temp.name)
        self.raw=self.root/"input.csv"
        self.eboot=self.root/"EBOOT.PBP"
        self.eboot.write_bytes(b"synthetic EBOOT")
        self.m=dict(environment="hardware",device_id="go-01",model="PSP Go",
                    firmware="test",storage="internal",power="battery",commit="a"*40,
                    sdk_digest="sha256:"+"b"*64,profile="audio-v1",storage_input_sha256=None)

    def make(self, offset=0, rows=None, **metadata):
        m=dict(self.m,**metadata)
        names=REQUIRED | (AUDIO if m.get("profile")=="audio-v1" else set())
        if m.get("storage_input_sha256"):
            names=names | OPTIONAL
        if rows is None:
            rows=[f"1,{name},{trial},333,166,{WORK[name]},{200+offset+trial},{CHECK.get(name,17)}"
                  for name in sorted(names) for trial in range(7)]
        self.raw.write_text(",".join(FIELDS)+"\n"+"\n".join(rows)+"\n")
        return archive(self.raw,self.eboot,self.root/"sessions",m)

    def test_repeated(self):
        for offset in (0,10,20):
            self.make(offset)
        r=aggregate(self.root/"sessions")
        self.assertFalse(r["excluded"])
        g=r["groups"][0]
        self.assertEqual(g["n_sessions"],3)
        self.assertEqual(g["status"],"descriptive_repeated_hardware")
        self.assertEqual(g["timings"][0]["session_medians_us"]["median"],213)
        self.assertEqual(g["comparisons"][0]["session_median_ratios"]["median"],1)

    def test_config_separation(self):
        self.make(0)
        self.make(1,environment="emulator")
        self.make(2,device_id="go-02")
        self.make(3,profile="legacy-0.5")
        self.make(4,storage="external")
        self.eboot.write_bytes(b"another binary")
        self.make(5)
        r=aggregate(self.root/"sessions")
        self.assertEqual(len(r["groups"]),6)
        self.assertTrue(all(g["n_sessions"]==1 for g in r["groups"]))
        self.assertFalse(r["excluded"])

    def test_duplicate_and_tampering(self):
        a=self.make(0); self.make(0)
        b=self.make(1)
        (b/"PSPPERF.CSV").write_bytes(b"tampered")
        r=aggregate(self.root/"sessions")
        self.assertEqual(len(r["excluded"]),3)
        self.assertFalse(r["groups"])

    def test_ignore_cached_report(self):
        a=self.make()
        (a/"report.json").write_text('{"fake":true}')
        self.assertEqual(aggregate(self.root/"sessions")["groups"][0]["n_sessions"],1)

    def test_missing_audio_and_legacy_metadata(self):
        rows=[f"1,{name},{trial},333,166,{WORK[name]},100,{CHECK[name]}"
              for name in sorted(REQUIRED) for trial in range(7)]
        self.make(rows=rows)
        self.make(1,profile=None)
        r=aggregate(self.root/"sessions")
        self.assertEqual(len(r["excluded"]),2)
        self.assertFalse(r["groups"])

    def test_mixed_clocks(self):
        rows=[f"1,{name},{trial},{222 if trial==0 else 333},166,{WORK[name]},100,{CHECK[name]}"
              for name in sorted(REQUIRED|AUDIO) for trial in range(7)]
        self.make(rows=rows)
        self.assertFalse(aggregate(self.root/"sessions")["groups"])

    def test_storage_disagreement(self):
        h="c"*64
        self.make(0,storage_input_sha256=h)
        rows=[f"1,{name},{trial},333,166,{WORK[name]},300,{CHECK.get(name,18)}"
              for name in sorted(REQUIRED|AUDIO|OPTIONAL) for trial in range(7)]
        self.make(rows=rows,storage_input_sha256=h)
        r=aggregate(self.root/"sessions")
        self.assertFalse(r["groups"])
        self.assertEqual(len(r["excluded"]),2)

if __name__=="__main__":
    unittest.main()
