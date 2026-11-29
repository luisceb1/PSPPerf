import io
import unittest
from tools.analyze import analyze, FIELDS

def report(lines):
    return analyze(io.StringIO(",".join(FIELDS)+"\n"+"\n".join(lines)+"\n"))

def paired():
    return [f"1,vector_add_{mode},{i},333,166,1048576,{us},1"
            for i in range(7) for mode,us in (("scalar",200),("vfpu",100))]

class AnalysisTests(unittest.TestCase):
    def test_complete(self):
        r=report(paired())
        self.assertEqual(r["comparisons"][0]["median_ratio"],2)
        self.assertTrue(r["missing"])
    def test_missing(self):
        self.assertIsNone(report(paired()[:-1])["comparisons"][0]["median_ratio"])
    def test_clock_mismatch(self):
        lines=paired()
        lines[1]=lines[1].replace(",333,",",222,")
        self.assertFalse(report(lines)["comparisons"][0]["complete"])
    def test_duplicates(self):
        lines=paired()
        r=report(lines+[lines[0]])
        self.assertTrue(r["issues"])
        self.assertFalse(r["comparisons"][0]["complete"])
    def test_failure(self):
        r=report(paired()+["1,vector_add_vfpu_failed,0,333,166,0,0,0"])
        self.assertFalse(r["comparisons"][0]["complete"])
    def test_checksum(self):
        lines=paired()
        lines[1]=lines[1][:-1]+"2"
        self.assertFalse(report(lines)["comparisons"][0]["complete"])
    def test_malformed(self):
        self.assertTrue(report(["1,broken"])["issues"])
    def test_audio_additive(self):
        r=report(["1,audio_output_256_first,0,333,166,256,0,0"])
        self.assertFalse(r["issues"])
        self.assertIn("audio_output_2048_drain",r["missing"])
        self.assertNotIn(0,r["missing"]["audio_output_256_first"])
        r=report(["1,audio_output_256_first_failed,0,333,166,0,0,0"])
        self.assertIn("audio_output_2048_drain",r["missing"])
        self.assertNotIn("audio_output_2048_drain",report(paired())["missing"])
    def test_wrong_workload_even_if_matched(self):
        r=report([line.replace(",1048576,",",100,") for line in paired()])
        self.assertFalse(r["comparisons"][0]["complete"])
        self.assertTrue(r["issues"])
    def test_wrong_checksum_even_if_matched(self):
        r=report([line[:-1]+"2" for line in paired()])
        self.assertFalse(r["comparisons"][0]["complete"])
    def test_storage_failure_detects_missing(self):
        r=report(["1,storage_seq_2048B_failed,0,333,166,0,0,0"])
        self.assertIn("storage_random_131072B",r["missing"])
    def test_unknown_test(self):
        self.assertTrue(report(["1,typo,0,333,166,1,100,1"])["issues"])
    def test_contradictory_skip(self):
        r=report(["1,storage_skipped,0,0,0,0,0,0","1,storage_seq_2048B,0,333,166,1048576,100,1"])
        self.assertTrue(r["issues"])
        self.assertFalse(r["summaries"])
    def test_skipped(self):
        self.assertEqual(report(["1,ge_transfer_skipped,0,0,0,0,0,0"])["skipped"],["ge_transfer_skipped"])
if __name__=="__main__":
    unittest.main()
