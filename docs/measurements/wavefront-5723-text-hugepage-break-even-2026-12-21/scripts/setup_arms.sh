#!/usr/bin/env bash
# Create 4 fresh copies of each arm with equal path lengths and identical file-cache state.
set -euo pipefail
W=$HOME/buster-fast-bench/5723-opencode-deepseek
A=$W/arms
rm -rf "$A"; mkdir -p "$A"
arms=(stck cnd4 cnd2 alt4 alt2)
copies=(c0 c1 c2 c3)
fsync1() { python3 -c 'import os,sys; fd=os.open(sys.argv[1],os.O_RDONLY); os.fsync(fd); os.close(fd)' "$1"; }
master() {
  case "$1" in
  stck) echo "$W/bin/buster-wf-cc" ;;
  cnd4|cnd2) echo "$W/bin/buster-wf-cc-thpA" ;;
  alt4|alt2) echo "$W/bin/buster-wf-cc-thpB" ;;
  esac
}
for c in "${copies[@]}"; do
  for arm in "${arms[@]}"; do
    mkdir -p "$A/$arm/$c"
    cat "$(master "$arm")" > "$A/$arm/$c/wf-cc"
    chmod 755 "$A/$arm/$c/wf-cc"
  done
done
sync
for c in "${copies[@]}"; do for arm in "${arms[@]}"; do fsync1 "$A/$arm/$c/wf-cc"; done; done
RES=$W/res/arms; mkdir -p "$RES"
: > "$RES/setup.txt"
for c in "${copies[@]}"; do
  for arm in "${arms[@]}"; do
    f="$A/$arm/$c/wf-cc"
    case "$arm" in
    cnd4|alt4|stck)
      "$W/bin/thpfile" -t -q -a 0 "$f" || true
      ;;
    cnd2)
      "$W/bin/thpfile" -t -q -a 1 -o 0 -n 0x200000 "$f" | tee -a "$RES/setup.txt"
      ;;
    alt2)
      "$W/bin/thpfile" -t -q -a 1 -o 0x200000 -n 0x200000 "$f" | tee -a "$RES/setup.txt"
      ;;
    esac
  done
done
sha256sum "$A"/*/*/wf-cc | sort -k2 > "$RES/arm_copies.sha256"
cat "$RES/setup.txt" | head -20
