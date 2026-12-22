d=$1/$2; mkdir -p $d; cd $d; Y=/home/user/buster/build/yarpgen-gcc/yarpgen
if ! $Y --std=c --out-dir=. --check-algo=hash --seed=$2 >/dev/null 2>&1; then echo "$2 generator failed"
else printf '#include "func.c"\n#include "driver.c"\n' > case.c
 for l in -O2 -O0; do if ! timeout 60 clang -w -Wno-incompatible-pointer-types -fno-strict-aliasing $l case.c -lm -o p 2>e; then echo "$2 $l $(grep -m1 -oE 'failed to convert GOTPCREL|relocation truncated|error: .*|undefined.*' e)"; break; fi; done; fi
cd /; [ -n "$KEEP" ] || rm -rf "$d"
