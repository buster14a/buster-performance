set -euo pipefail
export LC_ALL=C
ulimit -c 0
record=/workspace/c2-performance/docs/measurements/wavefront-c2-5715-2026-12-27
base=/workspace/c2-work/initial
src=/workspace/c2-src
dir=$(mktemp -d "$base/check-XXXXXX")
cd "$record"
for tool in capture seed pair; do
    clang -std=gnu17 -O1 -g -pedantic -Wall -Wextra -Werror -fno-omit-frame-pointer -fsanitize=address,undefined "$tool.c" -o "$dir/$tool"
done
for id in $(awk 'NR>1{print $1}' seeds.tsv); do
    stage=$(awk -v id="$id" '$1==id{print $4}' seeds.tsv)
    "$dir/seed" "$id" "$stage" "$src/src/buster/compiler/c_wavefront_$stage.c" | cmp - "$base/freeze/$id.c"
done
if "$dir/seed" B3 encode "$src/src/buster/compiler/c_wavefront_encode.c" 2>"$dir/negative.log"; then exit 1; fi
grep -q 'bad row' "$dir/negative.log"
if "$dir/seed" B9 encode "$src/src/buster/compiler/c_wavefront_encode.c" 2>"$dir/nonexistent.log"; then exit 1; fi
grep -q 'expected one seed' "$dir/nonexistent.log"
tool_sha=$(sha256sum "$src/build/wf_objcheck" | cut -d' ' -f1)
for id in base B1 B2; do
    "$dir/pair" "$id" "$base/$id" "$tool_sha" | cmp - "$base/$id/paired.tsv"
done
cd "$base/base/objects"
mkdir "$dir/objects"
export C2_OUT=$dir/objects
"$dir/capture" -pthread cond-main.o cond-clang.o -lm -o "$dir/clang"
"$dir/capture" -pthread cond-main.o cond-wf.o -lm -o "$dir/wf"
for f in cond-main.o cond-clang.o cond-wf.o; do cmp "$f" "$C2_OUT/$f"; done
rc=0
"$dir/capture" -pthread cond-main.o cond-wf.o -lm -o "$dir/wf" 2>"$dir/collision.log" || rc=$?
test "$rc" = 125
grep 'File exists' "$dir/collision.log"
test "$("$dir/clang")" = "$("$dir/wf")"
printf 'sanitized C tools, seed replay, pair receipts, capture and rejection checks passed\n'
