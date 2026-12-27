"""Synthetic fixtures only. Does not require any game data or innoextract."""
from pathlib import Path
import tempfile,sys,base64,unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'builder'))
import extract_installers as tool

class TestWrapper(unittest.TestCase):
    def run_case(self,payload,expected):
        with tempfile.TemporaryDirectory() as d:
            src,out=Path(d)/'stub.exe',Path(d)/'payload.exe'
            src.write_bytes(payload)
            self.assertEqual(tool.wrapped_setup(src,out).read_bytes(),expected)
    def test_wrappers(self):
        src=b'MZP\x00sample'+b'abcdef'*180000
        self.run_case(src,src)
        for prefix in [b'',b'header',b'MZP\0menu']:
            self.run_case(b'menu[SWASH]'+base64.b64encode(prefix+src)+b'[SWASH2]trailer',src)
    def test_broken(self):
        for b in [b'[SWASH]aGVsbG8=',b'[SWASH]%%%[SWASH2]',b'[SWASH][SWASH2]']:
            with self.assertRaises(ValueError): self.run_case(b,b'broken')
if __name__=='__main__':unittest.main()
