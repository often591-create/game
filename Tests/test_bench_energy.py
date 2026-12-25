"""In-memory unit fixtures only. No generated sample is delivered as a measurement."""
from pathlib import Path
import csv
import io
import json
import shutil
import subprocess
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
from bench_view import EXTENDED, render
from verify_benchmark import HEADER, LEGACY, PREVIOUS, compare, energy


def fixture(ua):
    # Deliberately unequal times check that watts are not averaged by frame.
    result, elapsed = [], 0
    for i in range(1200):
        dt, mv = (25, 4000) if i % 2 == 0 else (75, 3600)
        elapsed += dt
        power = -ua * mv / 1e9
        values = [i+1, elapsed/1000, dt, 1440, 720, 2, 1, 17, 0, "—", "—", f"{power:.2f} W",
                  "85%   31.2°C", ua, mv, 31.2, "discharging", elapsed % 1000, power*dt, 0, 1,
                  1, 12, 0, 0, 1, 0, 12, elapsed/10, 0, "combat60-v1", "unit", "test-only", 0, int(ua == -1000000)]
        assert len(values) == len(HEADER.split(","))
        result.append(dict(zip(HEADER.split(","), map(str, values))))
    return result


def csv_text(rows, header=HEADER):
    buf = io.StringIO()
    writer = csv.DictWriter(buf, fieldnames=header.split(","), extrasaction="ignore")
    writer.writeheader()
    writer.writerows(rows)
    return buf.getvalue()


def browser(a, b):
    # Execute this repository's report script in a DOM stub. No Android or
    # external network, and no script from the CSV can become JavaScript.
    script = r"""
const html=require('fs').readFileSync(0,'utf8');
const elements=new Map(),get=id=>{
 if(!elements.has(id)) elements.set(id,{clientWidth:0,textContent:'',setAttribute(){},
 getContext(){return {}},replaceChildren(){},appendChild(){}});
 return elements.get(id);
};
for(const [,id,text] of html.matchAll(/type="application\/json" id="(\w+)">([\s\S]*?)<\/script>/g))
 get(id).textContent=text;
const sandbox={window:{},devicePixelRatio:1,document:{getElementById:get,createElement:()=>get('dummy'),querySelectorAll:()=>[]}};
const script=html.split('<script>')[1].split('</script>')[0];
require('vm').runInNewContext(script,sandbox,{timeout:3000});
if(get('error').textContent)throw Error(get('error').textContent);
get('showA').onclick();get('showB').onclick();
console.log(JSON.stringify(['pairStatus','pairReason','meanEnergy','meanPower'].map(id=>get(id).textContent)));
"""
    out = subprocess.run(["node", "-e", script], input=render(a, b), check=True,
                         capture_output=True, encoding="utf-8")
    return json.loads(out.stdout)


class BatteryTests(unittest.TestCase):
    def setUp(self):
        self.a = fixture(-1000000)
        self.b = fixture(-800000)

    def test_time_weighted(self):
        self.assertEqual(HEADER, EXTENDED)
        result = energy(self.a)
        self.assertAlmostEqual(result["watts"], 3.7)
        self.assertAlmostEqual(result["mj"], 185)
        self.assertAlmostEqual(result["ma"], -1000)
        self.assertAlmostEqual(compare(self.a, self.b)["mj_change_pct"], -20)

    def test_reject_inconsistent(self):
        for field, value in (("width_px", "1280"), ("height_px", "640"), ("rt_mode", "1"),
                             ("rt_supported", "0"), ("adaptive", "1"), ("weather", "2"), ("car", "1"),
                             ("camera", "1"), ("lamps", "2"), ("audio", "0"), ("auto_clock", "1"),
                             ("fps_cap", "60"), ("traffic_mode", "3"), ("device", "other"),
                             ("emulator", "1"), ("battery_current_ua", ""), ("battery_voltage_mv", ""),
                             ("battery_current_ua", "400"), ("battery_state", "charging"),
                             ("battery_state", "plugged"), ("sample_age_ms", "2100"),
                             ("frame_mj", "0"), ("workload", "other"), ("traffic", "32"),
                             ("game_hour", "13"), ("rain", "1"), ("distance_m", "0")):
            with self.subTest(field=field, value=value):
                b = self.b.copy()
                b[19] = {**b[19], field: value}
                result = compare(self.a, b)
                self.assertFalse(result["comparable"])
                self.assertNotIn("mj_change_pct", result)
        self.b[0]["battery_temp_c"] = "40"
        self.assertFalse(compare(self.a, self.b)["comparable"])

    def test_legacy_is_not_power_evidence(self):
        old = list(csv.DictReader(io.StringIO(csv_text(self.a, LEGACY))))
        self.assertIsNone(energy(old)["mj"])
        self.assertFalse(compare(old, self.b)["comparable"])

    def test_variants(self):
        self.assertFalse(compare(self.a, self.a)["comparable"])
        old = list(csv.DictReader(io.StringIO(csv_text(self.a, PREVIOUS))))
        self.assertFalse(compare(old, self.b)["comparable"])
        for r in old:
            r["version"] = "prior"
        self.assertTrue(compare(old, self.b)["comparable"])
        self.a[9]["referenceTest"] = "0"
        self.assertFalse(compare(self.a, self.b)["comparable"])

    @unittest.skipUnless(shutil.which("node"), "Node.js required for JS dashboard checks")
    def test_dashboard(self):
        a = csv_text(self.a)
        status, reason, mj, watts = browser(a, csv_text(self.b))
        self.assertIn("條件相符", status)
        self.assertIn("不可比較", browser(a, a)[0])
        previous = csv_text(self.a, PREVIOUS)
        self.assertIn("不可比較", browser(previous, a)[0])
        self.assertIn("條件相符", browser(previous.replace(",unit,", ",prior,"), a)[0])
        self.assertIn("-20.00%", reason)
        self.assertEqual((mj, watts), ("148.00 mJ", "2.96 W"))
        self.b[10]["battery_state"] = "charging"
        self.assertIn("不可比較", browser(a, csv_text(self.b))[0])
        self.assertIn("不可比較", browser(csv_text(self.a, LEGACY), a)[0])
        self.b[10]["battery_state"] = "discharging"
        self.b[10]["fps_cap"] = "30"
        self.assertIn("幀率策略", browser(a, csv_text(self.b))[1])


if __name__ == "__main__":
    unittest.main()
