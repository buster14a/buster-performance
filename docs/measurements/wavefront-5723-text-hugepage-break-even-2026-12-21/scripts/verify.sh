#!/usr/bin/env bash
set -uo pipefail
W=$HOME/buster-fast-bench/5723-opencode-deepseek
RES=$W/res/verify; rm -rf "$RES"; mkdir -p "$RES"
echo "=== provenance"
{
  date -u +%Y-%m-%dT%H:%M:%SZ
  uname -a
  lscpu | grep -E 'Model name|Flags' | head -2
  echo "thp_enabled: $(cat /sys/kernel/mm/transparent_hugepage/enabled)"
  echo "thp_defrag: $(cat /sys/kernel/mm/transparent_hugepage/defrag)"
  echo "thp_shmem: $(cat /sys/kernel/mm/transparent_hugepage/shmem_enabled 2>/dev/null)"
  echo "cpu2_online: $(cat /sys/devices/system/cpu/cpu2/online 2>/dev/null)"
  echo "cpu10_online: $(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null)"
  echo "commit: $(cd "$W/src" && git rev-parse HEAD 2>/dev/null || echo exported)"
  "$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang" --version | head -2
  sha256sum "$W/bin/buster-wf-cc" "$W/bin/buster-wf-cc-thpA" "$W/bin/buster-wf-cc-thpB" "$W/bin/thpfile" "$W/bin/madvise_cost" "$W/bin/runpin" "$W/bin/askA_ask" "$W/bin/askA_nop" 2>/dev/null
} > "$RES/provenance.txt"
cat "$RES/provenance.txt"
echo "=== ELF headers"
for b in buster-wf-cc buster-wf-cc-thpA buster-wf-cc-thpB; do
  {
    echo "## $b"
    readelf -lW "$W/bin/$b"
    readelf -SW "$W/bin/$b" | grep -E ' \.text | \.rodata | \.data | \.bss |zzpad'
  } > "$RES/$b.elf.txt"
done

echo "=== process smaps verification of arm copies"
mkfifo "$RES/fifo"
for arm in stck cnd4 cnd2 alt4 alt2; do
  f="$W/arms/$arm/c0/wf-cc"
  ( "$f" -c "$W/small/intx.c" -o "$RES/fifo" >/dev/null 2>&1 ) &
  bg=$!
  pid=""
  for i in $(seq 1 200); do pid=$(pgrep -f "$f -c" | head -1); [ -n "$pid" ] && break; sleep 0.005; done
  if [ -n "$pid" ]; then
    grep -E "^[0-9a-f]+-[0-9a-f]+ .*$f|Rss:|FilePmdMapped:" "/proc/$pid/smaps" 2>/dev/null | head -6 > "$RES/arm_${arm}_smaps.txt"
    cat "$RES/fifo" >/dev/null 2>&1 || true
  fi
  wait $bg 2>/dev/null || true
  echo "-- $arm"; cat "$RES/arm_${arm}_smaps.txt"
done
rm -f "$RES/fifo"

echo "=== mounts"
cat /proc/mounts | grep -E ' / | /home | /tmp | /dev/shm | /run ' | head -10 > "$RES/mounts.txt"
cat "$RES/mounts.txt"

echo "=== unsupported/dirty refusal probe"
cp "$W/bin/buster-wf-cc-thpA" "$RES/dirty"
sync
python3 - "$RES/dirty" <<'PY' &
import mmap,os,sys,time
p=sys.argv[1]
fd=os.open(p,os.O_RDWR)
m=mmap.mmap(fd,0,mmap.MAP_SHARED,mmap.PROT_READ|mmap.PROT_WRITE)
m[100]=m[100]
m.flush() if False else None
print('holder ready',flush=True)
time.sleep(2.0)
os.close(fd)
PY
hold=$!
sleep 0.2
for i in 1 2 3; do
  "$W/bin/madvise_cost" -a 1 "$RES/dirty" || true
done
wait $hold 2>/dev/null || true
