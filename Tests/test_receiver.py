import sys, tempfile, unittest, json, uuid, contextlib, io
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"Receiver"))
from receiver import Inbox, private, validate


class ReceiverTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        with contextlib.redirect_stdout(io.StringIO()):
            self.box = Inbox(Path(self.temp.name))
            self.code = b"PAIR "+self.box.code.encode()
            self.token = self.box.process(self.code)
        self.exit = dict(app="ue",version="0.15",at=123,kind="exit",model="Phone",
                         sdk=36,id=str(uuid.uuid4()),reason=4,status=0,pssKB=5000)

    def test_auth_and_ack(self):
        self.assertTrue(private("10.0.2.2"))
        self.assertFalse(private("8.8.8.8"))
        self.assertEqual(len(self.token),64)
        self.assertFalse(self.box.process(self.code))
        raw = json.dumps(self.exit).encode()
        self.assertFalse(self.box.process(b"REPORT bad "+raw))
        packet = b"REPORT "+self.token.encode()+b" "+raw
        for i in range(2):
            self.assertEqual(self.box.process(packet),self.exit["id"])
        self.assertEqual(len(list(self.box.output.iterdir())),1)

    def test_only_expected_fields(self):
        for key,value in [("location",".."),("logcat","abc"),("id","../file"),("pssKB",float("nan"))]:
            self.assertFalse(validate({**self.exit,key:value}))
        item = {k:v for k,v in self.exit.items() if k not in ("status","pssKB","reason")}
        item.update(kind="frames",width=1440,height=720,frames=250,ms=10000,low1=7,fps=25,
                    mode=1,rtSupport=2,worstMs=70,over100=0)
        self.assertTrue(validate(item))
        item.update(app="vulkan",traffic=24,rt=2,cap=0,gpuSceneMs=5)
        self.assertFalse(validate(item))
        del item["rtSupport"]
        self.assertTrue(validate(item))
        item.update(gpuWorldMs=12.1,probeShaftMs=.019,below45=170,below60=220,gpuSamples=10)
        self.assertTrue(validate(item))
        self.assertFalse(validate({**item,"below45":231}))
        self.assertFalse(validate({**item,"below60":251}))
        self.assertFalse(validate({**item,"below45":"n/a"}))
        pair=dict(item,gpuSkyMs=35.6,gpuSkyBaseMs=2.3,gpuOpaqueMs=43,skyPairs=2)
        self.assertTrue(validate(pair))
        both=dict(pair,gpuNoReflectionMs=15.1,gpuWithReflectionMs=42.2,reflectionPairs=2)
        self.assertTrue(validate(both))
        self.assertTrue(validate({**both,"gpuWithReflectionMs":14}))
        for extra in ({"rt":0},{"reflectionPairs":9},{"gpuWithReflectionMs":-1},{"gpuNoReflectionMs":True}):
            self.assertFalse(validate({**both,**extra}))
        self.assertFalse(validate({**pair,"reflectionPairs":1}))
        self.assertFalse(validate({**pair,"skyPairs":11}))
        self.assertFalse(validate({**pair,"gpuOpaqueMs":-1}))
        self.assertFalse(validate({**item,"gpuSkyBaseMs":1}))
        self.assertTrue(validate({**pair,"gpuSkyMs":2.1}))  # preserve noisy negative deltas


if __name__=="__main__":
    unittest.main()
