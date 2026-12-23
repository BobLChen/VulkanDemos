"""Run the Debug APK on an attached Android device and verify presentation, VVL and readback."""

import argparse
import json
from pathlib import Path
import re
import secrets
import shutil
import struct
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
PACKAGE = "org.boblchen.vulkandemos"
CATALOG = ROOT / "app/src/main/assets/samples.tsv"


def check_sample(adb, options, name):
    sample = int(name.split("_")[0])
    run = secrets.randbelow(2_000_000_000) + 1
    prefix = f"run={run} sample={sample}"
    log_file = options.logs / (name + ".log")
    image_file = options.logs / (name + ".png")
    started = time.monotonic()

    def invoke(*args, timeout=20):
        return subprocess.run(adb + list(args), stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                              timeout=timeout, check=True).stdout

    if options.cold:
        invoke("shell", "am", "force-stop", PACKAGE)
    # The native callback stores the complete message, independent of logcat length limits.
    invoke("shell", "am", "start", "-n", PACKAGE + "/.MainActivity",
           "--ei", "sample", str(sample), "--ei", "run", str(run),
           "--ei", "frames", str(options.frames), "--ez", "exercise", str(options.exercise).lower())
    idle = 0
    deadline = started + options.timeout
    text = ""
    while time.monotonic() < deadline:
        time.sleep(0.25)
        raw = invoke("exec-out", "run-as", PACKAGE, "cat", "files/validation.log")
        text = raw.decode("utf-8", errors="replace")
        if f"END {prefix} " in text:
            break
        if time.monotonic() - started > 3:
            alive = subprocess.run(adb + ["shell", "pidof", PACKAGE + ":renderer"],
                                   stdout=subprocess.DEVNULL, timeout=8).returncode == 0
            idle = 0 if alive else idle + 1
            if idle >= 3:
                break
    log_file.write_text(text, encoding="utf-8")
    start = text.find(f"BEGIN {prefix}")
    text = text[start:] if start >= 0 else ""
    finish = re.search(rf"END {prefix} frames=(\d+) status=(\d+)", text)
    presented, code = map(int, finish.groups()) if finish else (0, -1)
    messages = re.findall(r"\[Vulkan (ERROR|WARNING)\] \[([^\]]+)\]", text)
    capture = re.search(r"capture=(\d+)x(\d+) varied=1", text)
    device = re.search(r"READY sample=\d+ size=\d+x\d+ device=([^\r\n]+)", text)
    layer = "layer=VK_LAYER_KHRONOS_validation" in text
    sync = "sync=on" in text
    controls = {}
    for label, index, count, value in re.findall(
            r"option=(.+?) index=(\d+) count=(\d+) value=(-?\d+)", text):
        item = controls.setdefault(label, {"expected": int(count), "values": []})
        if int(index) == len(item["values"]):
            item["values"].append(int(value))
    covered = bool(controls) and all(len(set(c["values"])) == c["expected"] for c in controls.values())
    image_ok = False
    if capture and finish:
        png = invoke("exec-out", "run-as", PACKAGE, "cat", "files/frame.png")
        if png.startswith(b"\x89PNG\r\n\x1a\n") and struct.unpack(">II", png[16:24]) == tuple(map(int, capture.groups())):
            image_file.write_bytes(png)
            image_ok = True
    pid = re.search(rf"BEGIN {prefix} pid=(\d+)", text)
    query = re.search(r"rayQuery=on triangles=(\d+) materials=(\d+) textures=(\d+)", text)
    ray_ok = not (62 <= sample <= 68) or (query and int(query[1]) > 0)
    proof = re.findall(r"\[Modern\] scene frame=(\d+) mode=(\d+) changed=(\d+) rgb=(\d+)", text)
    verified = sample <= 72 or ("[Modern] feature=" in text and "[Modern] ERROR" not in text and
                                bool(proof) and all(int(p[2]) > 16 and int(p[3]) > 0 for p in proof))
    passed = bool(verified and ray_ok and code == 0 and presented == options.frames and layer and sync and device and image_ok
                  and not messages and "[Vulkan " not in text and "ERROR " not in text and (not options.exercise or covered))
    return dict(sample=name, passed=passed, scene=proof, run=run, seconds=round(time.monotonic() - started, 3),
                status=code, presented=presented, device=device[1] if device else None,
                validation=layer, sync=sync, messages=messages, controls=controls,
                triangles=int(query[1]) if query else None, pid=int(pid[1]) if pid else None,
                capture=image_file.name if image_ok else None,
                resolution="x".join(capture.groups()) if image_ok else None)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--adb", default=shutil.which("adb"))
    parser.add_argument("--serial")
    parser.add_argument("--only", nargs="+", type=int)
    parser.add_argument("--frames", type=int)
    parser.add_argument("--timeout", type=int, default=120)
    parser.add_argument("--exercise", action="store_true")
    parser.add_argument("--cold", action="store_true", help="force-stop just this package before each launch")
    parser.add_argument("--logs", type=Path, default=ROOT / "build/validation")
    args = parser.parse_args()
    if not args.adb:
        parser.error("put adb on PATH or use --adb")
    if args.frames is None:
        args.frames = 36 if args.exercise else 12
    if not 1 <= args.frames <= 600 or args.timeout < 1:
        parser.error("frames must be between 1 and 600; timeout must be positive")
    adb = [args.adb] + (["-s", args.serial] if args.serial else [])
    names = [x.split("\t")[0] for x in CATALOG.read_text(encoding="utf-8").splitlines()]
    samples = {int(x.split("_")[0]): x for x in names}
    supported = {i for i, name in samples.items() if not args.exercise or i >= 73 or
                 any("ExerciseOption(" in p.read_text(encoding="utf-8") for p in (ROOT.parent / "examples" / name).glob("*.cpp"))}
    ids = sorted(set(args.only) if args.only else supported)
    if not ids or not set(ids) <= supported:
        parser.error("check sample numbers and exercise support")
    args.logs.mkdir(parents=True, exist_ok=True)
    results = []
    if not args.cold:
        subprocess.run(adb + ["shell", "am", "force-stop", PACKAGE], timeout=20, check=True)
    for number in ids:
        result = check_sample(adb, args, samples[number])
        results.append(result)
        status = "PASS" if result["passed"] else "FAIL"
        print(f'{status} {result["sample"]} frames={result["presented"]} VVL={result["validation"]} '
              f'sync={result["sync"]} messages={len(result["messages"])} {result["seconds"]}s', flush=True)
        (args.logs / "results.json").write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    passed = sum(x["passed"] for x in results)
    print(f"{passed}/{len(ids)} passed")
    return int(passed != len(ids))


if __name__ == "__main__":
    sys.exit(main())
