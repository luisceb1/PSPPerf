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
    def test_build_manifest(self):
        with tempfile.TemporaryDirectory() as d:
            root=Path(d)
            csv=root/"input.csv"
            csv.write_text(",".join(FIELDS)+"\n1,integer_xorshift,0,333,166,2000000,100,1\n")
            eboot=root/"EBOOT.PBP"
            binary=b"example binary"
            eboot.write_bytes(binary)
            build=root/"build-manifest.json"
            b=dict(schema=1,commit="a"*40,tree="b"*40,
                   sdk_image="pspdev/pspdev@sha256:"+"c"*64,
                   image_id="sha256:"+"d"*64,platform="linux/amd64",
                   compiler="test",eboot_sha256=hashlib.sha256(binary).hexdigest(),
                   eboot_bytes=len(binary))
            build.write_text(json.dumps(b))
            m=dict(environment="hardware",model="PSP Go",firmware="test",storage="internal",power="battery")
            target=archive(csv,eboot,root/"sessions",m,build)
            saved=json.loads((target/"manifest.json").read_text())
            self.assertEqual(saved["metadata"]["commit"],b["commit"])
            self.assertEqual(saved["build_manifest_sha256"],hashlib.sha256(build.read_bytes()).hexdigest())
            self.assertEqual((target/"build-manifest.json").read_bytes(),build.read_bytes())
            with self.assertRaises(ValueError):
                archive(csv,eboot,root/"sessions",dict(m,commit="f"*40),build)
            eboot.write_bytes(b"changed")
            with self.assertRaises(ValueError):
                archive(csv,eboot,root/"sessions",m,build)
if __name__=="__main__":
    unittest.main()
