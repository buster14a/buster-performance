import pathlib
import subprocess
import sys
import time

started = time.monotonic_ns()
result = subprocess.run(sys.argv[2:])
elapsed = time.monotonic_ns() - started
if result.returncode == 0:
    pathlib.Path(sys.argv[1]).write_text(f"{elapsed}\n")
sys.exit(result.returncode)
