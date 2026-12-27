#!/bin/sh
# Writes the smoke test as a job for colab-gpu to standard output: ./smoke-job.sh > job.tar.gz
set -eu
cd "$(dirname "$0")"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp kernel.ptx kernel.c smoke.c "$work"
cat > "$work/run.sh" << 'RUN'
set -eu
nvidia-smi --query-gpu=name,memory.total,mig.mode.current,power.limit,driver_version,pcie.link.gen.max,pcie.link.width.max --format=csv | tee out/card.csv
sha256sum kernel.ptx kernel.c smoke.c
cc -O2 -o smoke smoke.c -ldl
./smoke kernel.ptx 100 > out/smoke.txt || { cat out/smoke.txt; exit 1; }
cat out/smoke.txt
RUN
tar -C "$work" -czf - run.sh kernel.ptx kernel.c smoke.c
