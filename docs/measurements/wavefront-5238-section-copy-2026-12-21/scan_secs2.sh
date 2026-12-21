#!/bin/bash
set -euo pipefail
D=~/buster-fast-bench/5238-deepseek; IN=$D/inputs; OUT=/dev/shm/wf_secs_5238
rm -rf "$OUT"; mkdir -p "$OUT/lua" "$OUT/ctest"
lua=(); while IFS= read -r f; do lua+=("$f"); done < <(find "$IN/lua/src" -maxdepth 1 -type f -name "*.c" ! -name "luac.c" | LC_ALL=C sort)
(cd "$OUT/lua" && $D/buster-wf-cc-base3 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}")
ct=(); while IFS= read -r f; do ct+=("$f"); done < <(find "$IN/c-testsuite/tests/single-exec" -maxdepth 1 -type f -name "*.c" | LC_ALL=C sort)
(cd "$OUT/ctest" && $D/buster-wf-cc-base3 -w -c "${ct[@]}")
python3 - "$OUT" <<'PY'
import sys,subprocess,os,glob,re
root=sys.argv[1]
pat=re.compile(r'^\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)')
for d in ['lua','ctest']:
  for p in sorted(glob.glob(f"{root}/{d}/*.o")):
    out=subprocess.run(['readelf','-SW',p],capture_output=True,text=True).stdout
    sizes={}
    for line in out.splitlines():
      m=pat.match(line)
      if m: sizes[m.group(1)]=int(m.group(2),16)
    ro=sizes.get('.rodata',0); da=sizes.get('.data',0); td=sizes.get('.tdata',0)
    if ro>=4096 or da>=4096 or td>=4096:
      print(d,os.path.basename(p),'rodata',ro,'data',da,'tdata',td)
PY
rm -rf "$OUT"
