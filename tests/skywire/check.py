"""Keep the original Skywire replay command available."""
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[2]
subprocess.run(["python3", "tests/direct/check.py", "skywire"], cwd=root, check=True)
