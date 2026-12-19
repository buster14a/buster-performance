#!/bin/bash
set -euo pipefail
workload="$1"
root="$HOME/buster-fast-bench/5307-opencode"
work="/dev/shm/5307-opencode/work"
bin="$root/bin"
case "$workload" in
  lua) d="$work/make-lua"; src=src/lapi.c; hdr=src/lcode.h ;;
  musl) d="$work/make-musl"; src=musl/src/stdio/printf.c; hdr=musl/include/features.h ;;
  *) echo bad workload >&2; exit 2 ;;
esac
echo "=== host $(date -u +%FT%TZ) load=$(cat /proc/loadavg) ==="
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
clean_all() {
  cd "$d"
  rm -f .batch report.bin batch.manifest
  find job out -type f -delete
}
# warmup
clean_all; "$bin/elapsed" /usr/bin/make -s all >/dev/null
for round in 1 2 3 4 5; do
  clean_all
  echo "round=$round arm=make-clean $("$bin/elapsed" /usr/bin/make -s all)"
done
# header edits: each round touches the shared header and rebuilds dependents
for round in 1 2 3 4 5; do
  sleep 0.01
  touch "$d/$hdr"
  echo "round=$round arm=make-header $("$bin/elapsed" /usr/bin/make -s -C "$d" all)"
done
# source edits: each round touches one source and rebuilds one unit
for round in 1 2 3 4 5; do
  sleep 0.01
  touch "$d/$src"
  echo "round=$round arm=make-onefile $("$bin/elapsed" /usr/bin/make -s -C "$d" all)"
done
# no-op
rm -f "$d/report.bin"
echo "noop $("$bin/elapsed" /usr/bin/make -s -C "$d" all) report_exists=$([ -e "$d/report.bin" ] && echo yes || echo no)"
echo "=== host end $(date -u +%FT%TZ) load=$(cat /proc/loadavg) ==="
