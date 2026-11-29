import hashlib
import json
import tempfile
import unittest
from pathlib import Path
from tools.archive_session import archive
from tools.analyze import FIELDS

class ArchiveTests(unittest.TestCase):
    def test_archive(self):
        with tempfile.TemporaryDirectory() as d:
            root=Path(d)
            raw=(",".join(FIELDS)+"\n1,integer_xorshift,0,333,166,2000000,100,1\n").encode()
            csv=root/"input.csv"
            eboot=root/"EBOOT.PBP"
            csv.write_bytes(raw)
            eboot.write_bytes(b"synthetic test binary")
            m=dict(environment="hardware",model="PSP Go",firmware="test",storage="internal",power="battery",commit="a"*40,sdk_digest="sha256:"+"b"*64)
            a=archive(csv,eboot,root/"sessions",m)
            b=archive(csv,eboot,root/"sessions",m)
            self.assertNotEqual(a,b)
            self.assertEqual(a.parent.name,"hardware")
            self.assertEqual((a/"PSPPERF.CSV").read_bytes(),raw)
            manifest=json.loads((a/"manifest.json").read_text())
            self.assertEqual(manifest["csv_sha256"],hashlib.sha256(raw).hexdigest())
            self.assertEqual(manifest["eboot_sha256"],hashlib.sha256(eboot.read_bytes()).hexdigest())
            self.assertTrue(json.loads((a/"report.json").read_text())["missing"])
            m["environment"]="emulator"
            self.assertEqual(archive(csv,eboot,root/"sessions",m).parent.name,"emulator")
            m["sdk_digest"]="latest"
            with self.assertRaises(ValueError):
                archive(csv,eboot,root/"sessions",m)
if __name__=="__main__":
    unittest.main()
