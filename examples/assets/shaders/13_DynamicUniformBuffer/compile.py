"""Rebuild this example's shader stages with the shared compiler."""
from pathlib import Path
import subprocess
import sys

if __name__ == "__main__":
    root = Path(__file__).resolve()
    compiler = root.parents[4] / "tools/compile_shaders.py"
    number = root.parent.name.split("_")[0]
    sys.exit(subprocess.call([sys.executable, str(compiler), "--write", "--only", number]))
