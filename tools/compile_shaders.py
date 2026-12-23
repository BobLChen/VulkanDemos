"""Compile shader stages into build/shader-audit by default, without touching shipped binaries."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "examples/assets/shaders"
STAGES = set(".vert .frag .geom .tesc .tese .comp .rgen .rahit .rchit .rmiss .rint .rcall".split())


def run(command):
    result = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            encoding="utf-8", errors="replace", check=False)
    if result.returncode or re.search(r"\b(?:warning|error):", result.stdout, re.IGNORECASE):
        raise RuntimeError(result.stdout.strip() or f"{command[0]} exited with {result.returncode}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--only", type=int, nargs="+", help="Numbers of shader directories to build")
    parser.add_argument("--write", action="store_true", help="Update .spv files beside their GLSL sources")
    parser.add_argument("--jobs", type=int, default=min(8, os.cpu_count() or 1))
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("jobs must be positive")
    compiler = shutil.which("glslangValidator")
    validator = shutil.which("spirv-val")
    if not compiler or not validator:
        parser.error("add the Vulkan SDK bin directory to PATH")
    directories = {int(p.name.split("_")[0]): p for p in SOURCE.iterdir()
                   if p.is_dir() and re.fullmatch(r"\d+_\w+", p.name)}
    ids = sorted(set(args.only or directories))
    if not ids or set(ids) - directories.keys():
        parser.error("check the shader directory numbers under examples/assets/shaders")
    files = [p for i in ids for p in sorted(directories[i].rglob("*")) if p.suffix.lower() in STAGES]
    if not files:
        parser.error("no shader stages found")

    # Build and validate the entire selection first. Never hand the shell a source path.
    output = ROOT / "build/shader-audit"
    output.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=output) as tmp:
        def build(path):
            rel = path.relative_to(SOURCE)
            target = Path(tmp) / (str(rel) + ".spv")
            target.parent.mkdir(parents=True, exist_ok=True)
            try:
                run([compiler, "-V", "--target-env", "vulkan1.1", "-o", target, path])
                run([validator, "--target-env", "vulkan1.1", target])
            except (RuntimeError, OSError) as error:
                return f"{rel}\n{error}"
            return None

        with ThreadPoolExecutor(args.jobs) as pool:
            errors = [error for error in pool.map(build, files) if error]
        if errors:
            print("\n".join(errors), file=sys.stderr)
            return 1
        dest = SOURCE if args.write else output
        for source in files:
            name = str(source.relative_to(SOURCE)) + ".spv"
            target = dest / name
            target.parent.mkdir(parents=True, exist_ok=True)
            (Path(tmp) / name).replace(target)
    print(f"Compiled and validated {len(files)} shader stages in {len(ids)} directories. Output: {dest}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
