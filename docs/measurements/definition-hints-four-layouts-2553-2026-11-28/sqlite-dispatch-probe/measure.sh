#!/bin/bash
set -euo pipefail
. /workspace/.cloud-setup/activate.sh
export PATH="$(cd /workspace/buster && bash tools/ci/session-toolchain.sh stage):$PATH"
export LC_ALL=C DEBUGINFOD_URLS=
root=/tmp/buster-2553-cloud
d=/tmp/buster-2553-dispatch
h=/home/david/buster-fast-bench/pr-numbers-codex-6b0809fc
sq=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd "$root"
resource=$(find headers/home -type d -name include | head -1)
resource=/${resource#headers/}
resource=${resource%/include}
wrapper=(bwrap --ro-bind / / --bind /tmp /tmp --dev /dev --proc /proc --tmpfs /home --ro-bind /home/agent /home/agent --tmpfs /var/lib
 --ro-bind "$root/headers/usr/include" /usr/include --ro-bind "$root/headers$resource" "$resource"
 --ro-bind "$root/inputs/program-inputs" "$h/program-inputs" --ro-bind "$root/lua-5.4.8" "$h/program-inputs/lua-5.4.8"
 --ro-bind "$root/dispatch-programs" "$h/dispatch-programs" --ro-bind "$root/inputs/sqlite" "$sq" --setenv BUSTER_CLANG_RESOURCE_DIR "$resource")
export VALGRIND_LIB=$root/valgrind/usr/libexec/valgrind
mkdir -p "$d/dynamic/bin"
cd "$d/dynamic"
args=(--tier1 --lanes 1 -fno-asynchronous-unwind-tables -march=x86-64 -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sq" "-I$h/program-inputs" "$h/dispatch-programs/speedtest1-unity.c")
opts=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
for reg in control 12 15; do
 mkdir -p "$reg"
 diag=()
 if [[ $reg != control ]]; then diag=(--setenv BUSTER_DIAG_REGISTER "$reg"); fi
 "${wrapper[@]}" "${diag[@]}" --setenv BUSTER_TIER1_KINDS "$PWD/$reg/kinds" "$d/production/build/compiler" "${args[@]}" -o "$reg/sqlite.o" > "$reg/compile.log" 2>&1
 if [[ $reg == control ]]; then cmp "$reg/sqlite.o" "$root/head/speedtest1.o"; cmp "$reg/kinds" "$root/head/speedtest1.tags"; fi
 clang -no-pie "$root/images/pad-0.o" "$reg/sqlite.o" -lm -o "$reg/speedtest1"
 cp "$reg/speedtest1" "$PWD/bin/speedtest1"
 objdump -d --no-show-raw-insn "$PWD/bin/speedtest1" > "$reg/dis"
 "$PWD/bin/speedtest1" "${opts[@]}" --verify "$PWD/verify.db" > "$reg/verify"
 grep -qx 'Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739' "$reg/verify"
 "$root/valgrind/usr/bin/valgrind" --tool=callgrind --dump-instr=yes --compress-pos=no --callgrind-out-file="$reg/capture.cg" "$PWD/bin/speedtest1" "${opts[@]}" "$PWD/count.db" > "$reg/out" 2> "$reg/log"
 "$d/lookup" count "$reg/dis" "$reg/capture.cg" "$PWD/bin/speedtest1" 0 "$reg/kinds" > "$reg/functions.tsv" 2> "$reg/vdbe.tsv"
 grep -q $'^#check\tunmatched\t0$' "$reg/functions.tsv"
 gzip -f "$reg/capture.cg"
done
