#!/usr/bin/env bash
set -euo pipefail

mode="$1"
lanes="$2"
root="$(cd "$(dirname -- "$0")" && pwd)"
shopt -s nullglob
objects=("$root"/fixtures/buster-corpus-*/cxx-fixture-gcc)
if (( ${#objects[@]} != 1 )); then
    exit 1
fi
objects=("${objects[0]}/corpus_shapes.cpp.o" "${objects[0]}/corpus_throw.cpp.o")
gcc_dir="$(dirname "$(gcc -print-libgcc-file-name)")"
system_dir="$(dirname "$(gcc -print-file-name=crti.o)")"
common=("$system_dir/crti.o")
if [[ "$mode" == dynamic ]]; then
    flags=(-pie --dynamic-linker /lib64/ld-linux-x86-64.so.2)
    start=("$(gcc -print-file-name=Scrt1.o)" "${common[@]}" "$gcc_dir/crtbeginS.o")
    libs=(-lstdc++ -lm -lgcc_s -lgcc -lc -lgcc_s -lgcc)
    end=("$gcc_dir/crtendS.o" "$system_dir/crtn.o")
else
    flags=(-static)
    start=("$(gcc -print-file-name=crt1.o)" "${common[@]}" "$gcc_dir/crtbeginT.o")
    libs=(-lstdc++ -lm --start-group -lgcc -lgcc_eh -lc --end-group)
    end=("$gcc_dir/crtend.o" "$system_dir/crtn.o")
fi
input=("${start[@]}" "${objects[@]}" "-L$gcc_dir" "-L$system_dir" -L/lib "${libs[@]}" "${end[@]}")
temp=$(mktemp -d /dev/shm/buster-3454.XXXXXX)
trap 'rm -rf -- "$temp"' EXIT
cpu=2
if [[ "$lanes" == 8 ]]; then
    cpu=0-7
fi
for variant in base head; do
    taskset -c "$cpu" "$root/compiler-$variant" link-foreign "--lanes=$lanes" "${flags[@]}" -o "$temp/program-$variant" "${input[@]}"
    "$temp/program-$variant" > "$temp/$variant.stdout" 2> "$temp/$variant.stderr"
done
cmp "$temp/program-base" "$temp/program-head"
cmp "$temp/base.stdout" "$temp/head.stdout"
cmp "$temp/base.stderr" "$temp/head.stderr"
sha256sum "$temp/program-base" "$temp/program-head"
cat /proc/loadavg >&2
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8 >&2
taskset -c "$cpu" "$root/compiler-base" time-runs --copies 3 --runs 11 --warmups 3 --directory "$temp" \
    --build base "$root/compiler-base" --build head "$root/compiler-head" \
    --build base-again "$root/compiler-base" --build head-again "$root/compiler-head" --list \
    link-foreign "--lanes=$lanes" "${flags[@]}" -o "$temp/program-timed" "${input[@]}"
cat /proc/loadavg >&2
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8 >&2
