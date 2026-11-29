import io
import unittest
from tools.analyze import analyze, FIELDS, PIXEL, WORK, CHECK

def rows():
    return [f"1,{name},{i},333,166,{WORK[name]},{100 if name.endswith('_packed') else 200},{CHECK[name]}"
            for name in sorted(PIXEL) for i in range(7)]

def report(lines,profile="pixel-v1",storage=False):
    return analyze(io.StringIO(",".join(FIELDS)+"\n"+"\n".join(lines)+"\n"),profile,storage)

class PixelAnalysisTests(unittest.TestCase):
    def test_complete(self):
        r=report(rows())
        self.assertFalse(r["missing"])
        self.assertFalse(r["issues"])
        self.assertEqual(len(r["comparisons"]),6)
        self.assertTrue(all(c["complete"] and c["median_ratio"]==2 for c in r["comparisons"]))
    def test_incomplete(self):
        self.assertTrue(report(rows()[:-1])["missing"])
    def test_other_profile_rejected(self):
        self.assertTrue(report(rows(),"audio-v1")["issues"])
        self.assertTrue(report(rows()+["1,integer_xorshift,0,333,166,2000000,100,3781158709"])["issues"])
    def test_storage_rejected(self):
        self.assertTrue(report(rows(),storage=True)["issues"])
    def test_wrong_checksum(self):
        lines=rows()
        lines[0]=lines[0].rsplit(",",1)[0]+",0"
        self.assertTrue(report(lines)["issues"])
if __name__=="__main__":
    unittest.main()
