# Runs on the Colab VM: which GPU this is, then smoke.c with kernel.ptx. Exits non-zero unless the smoke test passes.
import os
import subprocess
import sys

os.chdir("/content")


def show(command, required=False):
    result = subprocess.run(command, shell=True, text=True, capture_output=True, timeout=180)
    print(f"$ {command}\n{result.stdout}{result.stderr}", flush=True)
    if required and result.returncode != 0:
        sys.exit(1)


show("nvidia-smi --query-gpu=name,memory.total,mig.mode.current,power.limit,driver_version,"
     "pcie.link.gen.max,pcie.link.width.max --format=csv")
show("nvidia-smi -L; lscpu | grep -E 'Model name|^CPU\\(s\\)'; free -g | head -2; nvcc --version | tail -2; ldd --version | head -1")
show("sha256sum kernel.ptx kernel.c smoke.c")
show("cc -O2 -o smoke smoke.c -ldl", required=True)
show("./smoke kernel.ptx 100", required=True)
