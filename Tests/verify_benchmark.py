"""Recompute frame times, check logcat, and compare matching battery-only runs."""
from pathlib import Path
import argparse
import csv
import math
import re
import sys

LEGACY = "frame,elapsed_s,frame_ms,width_px,height_px,rt_mode,rt_supported,traffic,adaptive,cpu_load,gpu_load,power,battery"
PREVIOUS = LEGACY + (",battery_current_ua,battery_voltage_mv,battery_temp_c,battery_state,sample_age_ms,frame_mj"
                   ",fps_cap,traffic_mode,weather,car,camera,lamps,audio,auto_clock,game_hour,distance_m,rain,workload,version,device,emulator")
HEADER = PREVIOUS + ",referenceTest"
RENDER = {"1": "A 標準直繪", "0": "B 批次繪製"}
CONDITIONS = {
    "width_px": "解析度", "height_px": "解析度", "rt_mode": "光追模式", "rt_supported": "光追支援",
    "adaptive": "畫質策略", "fps_cap": "幀率策略", "traffic_mode": "車流設定", "weather": "天氣",
    "car": "車款", "camera": "鏡頭", "lamps": "車燈", "audio": "聲音", "auto_clock": "日夜模式",
    "workload": "負載", "device": "裝置型號或系統",
}


def number(text):
    if text == "":
        return None
    value = float(text)
    if not math.isfinite(value):
        raise ValueError("non-finite sensor data")
    return value


def energy(rows):
    """Recompute from unrounded µA and mV. Never infer current from a rounded watt label."""
    modern = "battery_current_ua" in rows[0]
    problems = set()
    if not modern:
        problems.add("舊版 CSV 缺少電流、幀率策略與場景設定")
    if any(r["power"] in ("充電中", "已接電") or r.get("battery_state") in ("charging", "plugged") for r in rows):
        problems.add("充電中或已接電")
    if any(r.get("emulator") == "1" for r in rows):
        problems.add("模擬器")
    duration = mj = current_ms = 0.0
    frames = 0
    temps = []
    start = end = None
    if modern:
        for row in rows:
            dt = float(row["frame_ms"])
            age = number(row["sample_age_ms"])
            ua = number(row["battery_current_ua"])
            mv = number(row["battery_voltage_mv"])
            temp = number(row["battery_temp_c"])
            recorded = number(row["frame_mj"])
            state = row["battery_state"]
            if state == "pending" and not frames and float(row["elapsed_s"]) <= 1 and recorded is None:
                continue
            if temp is not None and age is not None and 0 <= age <= 2000:
                if start is None and float(row["elapsed_s"]) <= 1:
                    start = temp
                if float(row["elapsed_s"]) >= 59:
                    end = temp
                temps.append(temp)
            if (state != "discharging" or row["emulator"] != "0" or ua is None or not -2147483648 < ua < 0
                    or mv is None or mv <= 0 or age is None or not 0 <= age <= 2000):
                problems.add("缺少有效放電讀值")
                continue
            expected = -ua * mv * dt / 1e9
            if recorded is None or not math.isclose(recorded, expected, rel_tol=2e-6, abs_tol=1e-8):
                problems.add("每幀能量與電流、電壓、幀時不符")
                continue
            mj += expected
            duration += dt
            current_ms += ua * dt
            frames += 1
        if duration < 59000:
            problems.add("放電有效區間不足 59 秒")
    valid = not problems and frames > 0
    return {"problems": sorted(problems), "frames": frames, "duration": duration,
            "watts": mj / duration if valid else None, "mj": mj / frames if valid else None,
            "ma": current_ms / duration / 1000 if valid else None,
            "start_c": start, "end_c": end,
            "peak_c": max(temps) if temps else None}


def checkpoints(rows):
    """Sample matching wall-clock seconds, independent of the two frame rates."""
    i = 0
    for second in range(1, 61):
        while i < len(rows)-1 and float(rows[i]["elapsed_s"]) < second:
            i += 1
        yield rows[i]


def compare(a, b):
    """Only produce power and energy deltas for a controlled pair of completed runs."""
    left, right = energy(a), energy(b)
    reasons = set(left["problems"] + right["problems"])
    for key, label in CONDITIONS.items():
        values = {r.get(key) for group in (a, b) for r in group}
        if None not in values and (len(values) > 1 or "" in values):
            reasons.add(label + "不同或有變更")
    if all("workload" in group[0] for group in (a, b)):
        versions = [{r["version"] for r in group} for group in (a, b)]
        modes = [{r.get("referenceTest") for r in group} for group in (a, b)]
        if any(len(v) != 1 or v.intersection({"", "unknown", "null"}) for v in versions):
            reasons.add("版本缺失或有變更")
        if any(len(m) != 1 for m in modes):
            reasons.add("測試途中切換繪製模式")
        if versions[0] == versions[1] and set.union(*modes) != {"0", "1"}:
            reasons.add("同版本須使用不同的 A、B 繪製模式")
        if any(group[0]["workload"] not in ("combat60-v1","combat60-v2") for group in (a, b)):
            reasons.add("場景未核實")
        if any(group[0]["adaptive"] != "0" for group in (a, b)):
            reasons.add("畫質未鎖定")
        if left["start_c"] is None or right["start_c"] is None:
            reasons.add("缺少起始電池溫度")
        elif abs(left["start_c"] - right["start_c"]) > 2:
            reasons.add("起始電池溫差逾 2°C")
        for x, y in zip(checkpoints(a), checkpoints(b)):
            delta = abs(float(x["game_hour"]) - float(y["game_hour"]))
            if min(delta, 24-delta) > .02 or abs(float(x["rain"]) - float(y["rain"])) > .05:
                reasons.add("日照時刻或降雨不同")
            if abs(float(x["distance_m"]) - float(y["distance_m"])) > 30:
                reasons.add("路段進度不同")
            if abs(int(x["traffic"]) - int(y["traffic"])) > 2:
                reasons.add("實際車流不同")
    result = {"comparable": not reasons, "reasons": sorted(reasons)}
    if not reasons:
        for metric in ("mj", "watts"):
            result[metric + "_change_pct"] = 100 * (right[metric] / left[metric] - 1)
    return result


def verify(path, log=None):
    with Path(path).open(encoding="utf-8-sig", newline="") as stream:
        source = csv.DictReader(stream)
        if source.fieldnames not in (LEGACY.split(","), PREVIOUS.split(","), HEADER.split(",")):
            raise ValueError("unrecognized benchmark CSV")
        rows = list(source)
    assert rows, "no measured frames"
    total = 0.0
    steps = []
    modes = set()
    for i, row in enumerate(rows, 1):
        assert i == int(row["frame"]), "missing or duplicate frame"
        dt = float(row["frame_ms"])
        assert dt > 0 and math.isfinite(dt)
        total += dt
        assert abs(total - 1000 * float(row["elapsed_s"])) < 5, "time discontinuity"
        assert int(row["width_px"]) > 0 and int(row["height_px"]) > 0
        assert int(row["rt_mode"]) in (0, 1, 2)
        assert int(row["rt_supported"]) in (0, 1)
        assert int(row["rt_supported"]) or int(row["rt_mode"]) == 0
        assert int(row["adaptive"]) in (0, 1)
        assert int(row["traffic"]) >= 0 and None not in row and None not in row.values()
        if "workload" in row:
            if "referenceTest" in row:
                assert row["referenceTest"] in RENDER
            for key in ("camera", "lamps", "weather", "traffic_mode", "car", "fps_cap"):
                assert int(row[key]) >= 0, key
            assert all(row[key] in ("0", "1") for key in ("audio", "auto_clock", "emulator"))
            assert 0 <= float(row["game_hour"]) <= 24 and 0 <= float(row["rain"]) <= 1
            assert math.isfinite(float(row["distance_m"]))
        modes.add((int(row["width_px"]), int(row["height_px"]), int(row["rt_mode"])))
        steps.append(dt)
    assert total >= 59995 and total - steps[-1] < 60005, "incomplete or excess frames"
    n = len(steps)
    steps.sort()
    tail = steps[-math.ceil(n / 100):]
    measured = (n * 1000 / total, len(tail) * 1000 / sum(tail),
                steps[math.ceil(.99 * n) - 1], steps[-1])
    print(f"{n} frames / {total/1000:.4f} s")
    print("Average %.2f FPS, 1%% low %.2f FPS, P99 %.2f ms, worst %.2f ms" % measured)
    print("Width, height, RT:", sorted(modes))
    strategy = rows[0].get("referenceTest")
    title = RENDER.get(strategy, "未記錄")
    if strategy in RENDER and int(rows[0]["rt_mode"]):
        title += " + RT 全重建" if strategy == "1" else " + RT refit"
    print("遊戲版本", rows[0].get("version", "舊版 CSV"), "繪製模式", title)
    for field in ("cpu_load", "gpu_load", "power", "battery"):
        values = {r[field] for r in rows}
        print(field, len(values), "distinct values, final", rows[-1][field])
    e = energy(rows)
    if e["problems"]:
        print("整機能耗不可比較  " + "、".join(e["problems"]))
    else:
        print("整機估算 %.3f W / %.3f mJ/幀 / %+.1f mA / %.3f 秒有效讀值" %
              (e["watts"], e["mj"], e["ma"], e["duration"] / 1000))
    if e["start_c"] is not None and e["end_c"] is not None:
        print("電池溫度 %.1f → %.1f°C，最高 %.1f°C" % (e["start_c"], e["end_c"], e["peak_c"]))
    if log:
        text = Path(log).read_text(encoding="utf-8-sig")
        actual = re.findall(r"60s: (\d+) frames ([\d.]+) FPS, 1% low ([\d.]+), P99 ([\d.]+) ms, worst ([\d.]+) ms, over ([\d.]+)%", text)
        assert len(actual) == 1 and int(actual[0][0]) == n, "wrong game or frame count"
        assert "FATAL EXCEPTION" not in text
        for got, expected in zip(measured, actual[0][1:5]):
            assert abs(got - float(expected)) < .02, (got, expected)
        # Exported decimals may round borderline intervals onto the threshold.
        low = sum(x > 1000 / 60 + .001 for x in steps)
        high = sum(x >= 1000 / 60 - .001 for x in steps)
        assert 100*low/n - .01 <= float(actual[0][-1]) <= 100*high/n + .01
        print("PASS  frame count, FPS, 1% low, P99, slowest and budget misses agree with renderer")
    return rows


if __name__ == "__main__":
    if not sys.stdout.isatty():
        sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser(description="驗證逐幀 CSV，選填 logcat 或第二份 CSV")
    parser.add_argument("csv", type=Path)
    parser.add_argument("log", type=Path, nargs="?")
    parser.add_argument("--compare", type=Path, help="以第一份 CSV 為基準")
    args = parser.parse_args()
    first = verify(args.csv, args.log)
    if args.compare:
        pair = compare(first, verify(args.compare))
        if pair["comparable"]:
            print("B 相對 A 的整機變化  平均功率 %+.2f%%，每幀能量 %+.2f%%" %
                  (pair["watts_change_pct"], pair["mj_change_pct"]))
        else:
            print("兩次實測不可比較  " + "、".join(pair["reasons"]))
