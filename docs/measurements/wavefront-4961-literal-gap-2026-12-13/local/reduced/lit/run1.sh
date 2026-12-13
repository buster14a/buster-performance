#!/bin/bash
# usage: run1.sh CC  -- compile each function alone (one unit per function) so one crash doesn't hide the rest
cc="$1"; tag="$2"
rm -rf "$tag"; mkdir -p "$tag"
python3 - "$tag" <<'PY'
import re, sys
tag = sys.argv[1]
src = open("lits.c").read().splitlines()
# pairs: id_fN line then fN line
i = 0
while i < len(src):
    a, b = src[i], src[i+1]
    fn = re.search(r" (f\d+)\(int s", b).group(1)
    open("%s/%s.c" % (tag, fn), "w").write(a + "\n" + b + "\n")
    i += 2
PY
for f in "$tag"/f*.c; do "$cc" -c "$f" -o "${f%.c}.o" 2> "${f%.c}.err" || echo "COMPILE-FAIL $(basename $f) $(cat ${f%.c}.err | head -1)"; done
