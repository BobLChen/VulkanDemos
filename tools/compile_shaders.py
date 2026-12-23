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
STAGES = set(".vert .frag .geom .tesc .tese .comp .rgen .rahit .rchit .rmiss .rint .rcall .mesh .task".split())


def run(command):
    result = subprocess.run(command, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            encoding="utf-8", errors="replace", check=False)
    if result.returncode or re.search(r"\b(?:warning|error):", result.stdout, re.IGNORECASE):
        raise RuntimeError(result.stdout.strip() or f"{command[0]} exited with {result.returncode}")


def normalize_debug_paths(target, env):
    # DebugInfo.100 includes the compiler's output path and current directory.
    # Keep source locations, but remove the random staging path and local checkout.
    dis, assemble = shutil.which("spirv-dis"), shutil.which("spirv-as")
    if not dis or not assemble:
        raise RuntimeError("SPIRV-Tools required to normalize non-semantic debug info")
    source = target.with_suffix(".spvasm")
    run([dis, "--raw-id", target, "-o", source])
    asm = source.read_text(encoding="utf-8")
    for path, value in [(target, target.name), (ROOT, ".")]:
        asm = asm.replace(str(path).replace("\\", "\\\\"), value)
    source.write_text(asm, encoding="utf-8")
    run([assemble, "--preserve-numeric-ids", "--target-env", env, source, "-o", target])


def set_float_controls(target, env):
    # GLSL does not expose this SPIR-V 1.6 execution mode. Use SPIRV-Tools to
    # reference the actual entry point and type IDs, independent of their names.
    dis, assemble = shutil.which("spirv-dis"), shutil.which("spirv-as")
    if not dis or not assemble:
        raise RuntimeError("SPIRV-Tools required to set FPFastMathDefault")
    source = target.with_suffix(".spvasm")
    run([dis, "--raw-id", target, "-o", source])
    asm = source.read_text(encoding="utf-8")
    def find(pattern):
        match = re.search(pattern, asm)
        if not match:
            raise RuntimeError(f"Unexpected SPIR-V, missing {pattern}")
        return match[1]
    entry = find(r'OpEntryPoint GLCompute (%\d+) "main"')
    fp = find(r'(%\d+) = OpTypeFloat 32')
    unsigned = find(r'(%\d+) = OpTypeInt 32 0')
    zero = find(rf'(%\d+) = OpConstant {unsigned} 0\b')
    asm = asm.replace("OpCapability Shader", "OpCapability Shader\nOpCapability FloatControls2", 1)
    asm = re.sub(r"^(\s*Op(?:Extension|ExtInstImport|MemoryModel)\b|\s*%\d+ = OpExtInstImport)",
                 lambda m: 'OpExtension "SPV_KHR_float_controls2"\n' + m[1], asm, count=1, flags=re.M)
    asm = re.sub(r"^.*OpEntryPoint .*$", lambda m: m[0] + f"\nOpExecutionModeId {entry} FPFastMathDefault {fp} {zero}",
                 asm, count=1, flags=re.M)
    source.write_text(asm, encoding="utf-8")
    run([assemble, "--target-env", env, source, "-o", target])


def binary_path(path):
    path = path.relative_to(SOURCE)
    if path.suffix == ".spvasm":
        path = path.with_suffix("")
    return Path(str(path) + ".spv")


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
    files = [p for i in ids for p in sorted(directories[i].rglob("*")) if p.suffix.lower() in STAGES or
             (p.suffix == ".spvasm" and p.with_suffix("").suffix in STAGES)]
    if len(set(map(binary_path, files))) != len(files):
        parser.error("multiple sources target the same SPIR-V file")
    assembler = shutil.which("spirv-as")
    if not assembler and any(p.suffix == ".spvasm" for p in files):
        parser.error("add spirv-as from the Vulkan SDK to PATH")
    if not files:
        parser.error("no shader stages found")

    # Build and validate the entire selection first. Never hand the shell a source path.
    output = ROOT / "build/shader-audit"
    output.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=output) as tmp:
        def build(path):
            rel = path.relative_to(SOURCE)
            target = Path(tmp) / binary_path(path)
            target.parent.mkdir(parents=True, exist_ok=True)
            try:
                env = "vulkan1.3" if int(rel.parts[0].split("_")[0]) >= 73 else "vulkan1.1"
                if path.suffix == ".spvasm":
                    run([assembler, "--target-env", env, "-o", target, path])
                else:
                    with path.open("rb") as stage:
                        marker = stage.readline(96)
                    flags = ["-gV"] if marker.startswith(b"// NonSemantic.Shader.DebugInfo.") else []
                    run([compiler, "-V", "--target-env", env, *flags, "-o", target, path.relative_to(ROOT)])
                    if flags:
                        normalize_debug_paths(target, env)
                    if path.suffix == ".comp" and marker.startswith(b"// FPFastMathDefault float32 None"):
                        set_float_controls(target, env)
                run([validator, "--target-env", env, target])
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
            name = binary_path(source)
            target = dest / name
            target.parent.mkdir(parents=True, exist_ok=True)
            (Path(tmp) / name).replace(target)
    print(f"Compiled and validated {len(files)} shader stages in {len(ids)} directories. Output: {dest}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
