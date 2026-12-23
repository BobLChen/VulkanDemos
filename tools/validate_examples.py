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
MESSAGES = re.compile(r"^\[Vulkan (ERROR|WARNING)\] \[([^]]+)\]", re.MULTILINE)


def validate(name, args):
    exe = args.bin / (name + (".exe" if os.name == "nt" else ""))
    log = args.logs / (name + ".log")
    command = [str(exe), f"--frames={args.frames}"]
    if not args.visible:
        command.append("--hidden")
    start = time.monotonic()
    env = os.environ.copy()
    env["VK_LAYER_VALIDATE_SYNC"] = "1"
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
    presented = re.search(r"^\[Demo\] presented=(\d+)$", text, re.MULTILINE)
    frames = int(presented.group(1)) if presented else 0
    active = "[Vulkan] active layer: VK_LAYER_KHRONOS_validation" in text
    clean = not messages and not re.search(r"^Validation (?:Error|Warning|Performance Warning):", text, re.MULTILINE)
    passed = code == 0 and active and clean and frames == args.frames
    return dict(sample=name, passed=passed, seconds=round(elapsed, 3), exit=code,
                validation=active, presented=frames, messages=messages)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bin", type=Path, default=ROOT / "build/examples/Release")
    parser.add_argument("--logs", type=Path, default=ROOT / "build/validation")
    parser.add_argument("--frames", type=int, default=8)
    parser.add_argument("--timeout", type=int, default=120)
    parser.add_argument("--only", type=int, nargs="+", help="Run the specified sample numbers")
    parser.add_argument("--visible", action="store_true", help="Show windows while testing")
    args = parser.parse_args()
    if args.frames < 1 or args.timeout < 1:
        parser.error("frames and timeout must be positive")
    args.bin = args.bin.resolve()
    args.logs = args.logs.resolve()
    args.logs.mkdir(parents=True, exist_ok=True)

    # Discover source directories, not executables. Missing build targets must fail.
    samples = {int(p.name.split("_")[0]): p.name for p in (ROOT / "examples").iterdir()
               if p.is_dir() and re.fullmatch(r"\d+_\w+", p.name)}
    ids = sorted(set(args.only or samples))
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
