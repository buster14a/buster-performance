#!/usr/bin/env bash
# usage: perfstat.sh SET PAD  -- (under the lock) perf stat -r 7 of one batch process on CPU 2: old with the pool, head
# without it, head with it
set -uo pipefail
set_="$1"; pad="$2"
D=$HOME/buster-fast-bench/4961-records-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
if [ "$set_" = musl ]; then
  FL=(-c -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$M/arch/x86_64" "-I$M/arch/generic" "-I$C/musl-generated/obj/src/internal" "-I$M/src/include" "-I$M/src/internal" "-I$C/musl-generated/obj/include" "-I$M/include")
  mapfile -t FILES < "$D/musl.files"
else
  SY=$HOME/buster-fast-bench/wf-vs-tape-agy/synth/syn_headers_200
  FL=(-c -w "-I$SY/inc")
  mapfile -t FILES < <(ls "$SY"/*.c)
fi
S=$(mktemp -d /dev/shm/4961rec-ps.XXXXXX)
trap "rm -rf $S" EXIT
cp --reflink=never "$D/bin/old-p$pad/buster-wf-cc" "$S/old"; cp --reflink=never "$D/bin/head-p$pad/buster-wf-cc" "$S/head"; sync
cd "$S"
cat /proc/loadavg
for arm in "old pool" "head --no-preamble-pool" "head pool"; do
  set -- $arm; b=$1; f=$2; [ "$f" = pool ] && f=""
  echo "# $b ${f:-(pool on)}"
  "$S/$b" $f --preamble-stats "${FL[@]}" "${FILES[@]}" 2>&1 >/dev/null | head -1
  taskset -c 2 perf stat -r 7 -e task-clock,page-faults,cycles:u,cycles:k,instructions:u 2>&1 "$S/$b" $f "${FL[@]}" "${FILES[@]}" | grep -E "task-clock|page-faults|cycles|instructions|elapsed"
done
cat /proc/loadavg
