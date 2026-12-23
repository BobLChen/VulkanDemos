"""Launch each numbered sample on a real Vulkan device and check presentation and validation."""

import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
# Samples with instrumented controls. No mouse or keyboard events are sent.
EXERCISE = {1, 6, 8, 9, 10, 12, 13, 14, 17, 19, 20, 22, 24, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 41, 42, 43, 45, 48, 52, 53, 55, 56, 60, 64, 65, 66, 67, 68, 69, 70, 71, 72}
MESSAGES = re.compile(r"^\[Vulkan (ERROR|WARNING)\] \[([^]]+)\]", re.MULTILINE)


def validate(name, args):
    exe = args.bin / (name + (".exe" if os.name == "nt" else ""))
    log = args.logs / (name + ".log")
    command = [str(exe), f"--frames={args.frames}"]
    if args.exercise:
        command.append("--exercise")
    if not args.visible:
        command.append("--hidden")
    image = args.logs / (name + ".png")
    if args.capture:
        command.append("--capture=" + image.name)
    if args.rebuilt:
        command.append("--shader-root=" + str(ROOT / "build/shader-audit"))
    start = time.monotonic()
    env = os.environ.copy()
    env["VK_LAYER_VALIDATE_SYNC"] = "1"
    env["VK_LAYER_SYNCVAL_SHADER_ACCESSES_HEURISTIC"] = "1"
    if args.gpu_assisted:
        command.append("--gpu-assisted")
        env["VK_LAYER_GPUAV_ENABLE"] = "1"
        # None of the examples uses EXT_mesh_shader or KHR_ray_tracing_pipeline (62-68 use NV).
        env["VK_LAYER_GPUAV_MESH_SHADING"] = "0"
        env["VK_LAYER_GPUAV_VALIDATE_TRACE_RAY"] = "0"
    with log.open("wb") as output:
        try:
            code = subprocess.run(command, cwd=args.logs, stdout=output, stderr=subprocess.STDOUT,
                                  env=env, timeout=args.timeout, check=False).returncode
        except subprocess.TimeoutExpired:
            code = "timeout"
        except OSError as error:
            code = str(error)
    elapsed = time.monotonic() - start
    text = log.read_text(encoding="utf-8", errors="replace")
    messages = MESSAGES.findall(text)
    hardware = re.search(r"^\[Demo\] device=(.+)$", text, re.MULTILINE)
    presented = re.search(r"^\[Demo\] presented=(\d+)$", text, re.MULTILINE)
    frames = int(presented.group(1)) if presented else 0
    active = "[Vulkan] active layer: VK_LAYER_KHRONOS_validation" in text
    clean = not messages and not re.search(r"^Validation (?:Error|Warning|Performance Warning):", text, re.MULTILINE)
    capture = re.search(r"^\[Demo\] capture=(\d+x\d+) varied=1$", text, re.MULTILINE)
    image_ok = bool(capture and image.is_file() and image.stat().st_size > 0)
    controls = {}
    for label, index, count, value in re.findall(
            r"^\[Demo\] option=(.+?) index=(\d+) count=(\d+) value=(-?\d+)$", text, re.MULTILINE):
        control = controls.setdefault(label, {"expected": int(count), "values": []})
        if int(index) == len(control["values"]):
            control["values"].append(int(value))
    exercised = bool(controls) and all(len(set(c["values"])) == c["expected"] for c in controls.values())
    passed = (code == 0 and active and clean and frames == args.frames
              and (not args.capture or image_ok) and (not args.exercise or exercised))
    return dict(sample=name, passed=passed, seconds=round(elapsed, 3), exit=code,
                gpu_assisted=args.gpu_assisted, device=hardware.group(1) if hardware else None,
                validation=active, presented=frames, messages=messages, rebuilt=args.rebuilt,
                exercise=args.exercise, controls=controls,
                capture=image.name if image_ok else None, resolution=capture.group(1) if capture else None)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bin", type=Path, default=ROOT / "build/examples/Release")
    parser.add_argument("--logs", type=Path, default=ROOT / "build/validation")
    parser.add_argument("--frames", type=int, help="Defaults to 8, or 36 with --exercise")
    parser.add_argument("--exercise", action="store_true", help="Cycle supported controls and require coverage")
    parser.add_argument("--timeout", type=int, default=120)
    parser.add_argument("--only", type=int, nargs="+", help="Run the specified sample numbers")
    parser.add_argument("--visible", action="store_true", help="Show windows while testing")
    parser.add_argument("--capture", action="store_true", help="Save the last frame and reject flat colors")
    parser.add_argument("--rebuilt", action="store_true", help="Use SPIR-V produced by tools/compile_shaders.py")
    parser.add_argument("--gpu-assisted", action="store_true", help="Request GPU-assisted validation (Vulkan 1.2)")
    args = parser.parse_args()
    if args.frames is None:
        args.frames = 36 if args.exercise else 8
    if args.rebuilt and not (ROOT / "build/shader-audit").is_dir():
        parser.error("run tools/compile_shaders.py first")
    if args.frames < 1 or args.timeout < 1:
        parser.error("frames and timeout must be positive")
    args.bin = args.bin.resolve()
    args.logs = args.logs.resolve()
    args.logs.mkdir(parents=True, exist_ok=True)

    # Discover source directories, not executables. Missing build targets must fail.
    samples = {int(p.name.split("_")[0]): p.name for p in (ROOT / "examples").iterdir()
               if p.is_dir() and re.fullmatch(r"\d+_\w+", p.name)}
    ids = sorted(set(args.only or (EXERCISE if args.exercise else samples)))
    if args.exercise and not set(ids) <= EXERCISE:
        parser.error("selected sample does not have an exercise sequence")
    if not ids or set(ids) - samples.keys():
        parser.error("check the sample numbers in examples/")
    results = []
    for number in ids:
        result = validate(samples[number], args)
        results.append(result)
        state = "PASS" if result["passed"] else "FAIL"
        print(f'{state} {result["sample"]}: exit={result["exit"]} '
              f'frames={result["presented"]} messages={len(result["messages"])} '
              f'{result["seconds"]:.2f}s', flush=True)
    (args.logs / "results.json").write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    passed = sum(r["passed"] for r in results)
    print(f"{passed}/{len(results)} passed. Logs in {args.logs}")
    return int(passed != len(results))


if __name__ == "__main__":
    sys.exit(main())
