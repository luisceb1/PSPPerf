import hashlib
import unittest
from tools.build_manifest import validate

class BuildManifestTests(unittest.TestCase):
    def test_validation(self):
        binary = b"test EBOOT"
        m = dict(schema=1, commit="a"*40, tree="b"*40,
                 sdk_image="pspdev/pspdev@sha256:"+"c"*64,
                 image_id="sha256:"+"d"*64, platform="linux/amd64",
                 compiler="psp-gcc test", eboot_sha256=hashlib.sha256(binary).hexdigest(),
                 eboot_bytes=len(binary))
        self.assertEqual(validate(m, binary), m)
        with self.assertRaises(ValueError):
            validate(m, b"changed")
        for key, value in (("sdk_image", "pspdev/pspdev:latest"), ("commit", "abc"),
                           ("platform", "linux/arm64"), ("eboot_bytes", 0),
                           ("compiler", "")):
            with self.assertRaises(ValueError):
                validate(dict(m, **{key:value}), binary)

if __name__ == "__main__":
    unittest.main()
