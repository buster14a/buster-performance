#!/bin/bash
set -euo pipefail
start=$PWD
. /workspace/.cloud-setup/activate.sh
export PATH="$(bash "$start/tools/ci/session-toolchain.sh" stage):$PATH"
cc=/workspace/scratch/tier1-3479/build/compiler
cd /tmp/buster-3479-distance
root=$PWD
mkdir -p fixtures
cp /tmp/buster-3479-hybrid-evidence/fixtures/* fixtures/
python - <<'PY'
from pathlib import Path
for name in ['short','harness']:
    p=Path('fixtures')/(name+'.c')
    src=p.read_text()
    start=src.index('        const Kernel *k = 0;')
    end=src.index('            ',src.index('        if (k)\n        {',start)+len('        if (k)\n        {\n'))
    src=src[:start]+'''        for (size_t i = 0; i < sizeof(kernels) / sizeof(kernels[0]); i += 1)
        {
            const Kernel *k = &kernels[i];
            if (strcmp(argv[1], "all") != 0 && strcmp(k->name, argv[1]) != 0) continue;
'''+src[end:]
    p.write_text(src)
PY
res="$(clang -print-resource-dir)/include"
for arch in znver5 x86-64; do
 for side in distance hybrid scalar baseline clang; do
  if [[ $side == hybrid ]]; then cp "/tmp/buster-3479-hybrid-evidence/hybrid-$arch.o" "$side-$arch.o"
  elif [[ $side == clang ]]; then clang -O2 -ffreestanding -ffp-contract=off -march="$arch" -c fixtures/kernels.c -o "$side-$arch.o"
  else
   args=(--tier1 --tier1-strict --tier1-report -O2 -ffp-contract=off -march="$arch" -ffreestanding -isystem "$res")
   c="$root/baseline"
   if [[ $side == scalar ]]; then args+=(--tier1-passes=-vectorize); fi
   if [[ $side == distance ]]; then c=$cc; args+=(--verify); fi
   "$c" "${args[@]}" -c fixtures/kernels.c -o "$side-$arch.o" > "$side-$arch.log" 2>&1
  fi
  if [[ $arch == znver5 && -f results-znver5/$side.o ]]; then objcopy --dump-section .text=cloud.text "$side-$arch.o"; objcopy --dump-section .text=control.text "results-znver5/$side.o"; cmp cloud.text control.text; fi
  for prog in short harness; do
   clang -O2 -no-pie "fixtures/$prog.c" "$side-$arch.o" -o "$prog-$side-$arch" -lm
  done
 done
done
