#!/bin/bash
set -euo pipefail
D=$HOME/buster-fast-bench/4273-antigravity
FB=/dev/shm/4273-antigravity/ldc-fallback
rm -rf "$FB" /dev/shm/4273-antigravity/hello_pie
mkdir -p "$FB" /dev/shm/4273-antigravity/hello_pie
ln -s "$D/bin/buster-ld-wave6" "$FB/buster-ld"
cp -f "$D/bin/buster-ldc-wave6" "$FB/buster-ldc"
line=$(grep -P "^base\t" $D/lists/wave6/hello_pie.mt.list)
IFS=$'\t' read -r -a bf <<< "$line"
(cd "${bf[2]}" && "${bf[@]:3}" >/dev/null 2>&1)
line=$(grep -P "^buster_ld\t" $D/lists/wave6/hello_pie.mt.list)
IFS=$'\t' read -r -a f <<< "$line"
fb_args=()
skip_next=0
for a in "${f[@]:4}"; do
  if [ "$skip_next" = 1 ]; then
    fb_args+=("$FB/fb.out")
    skip_next=0
  elif [ "$a" = "-o" ]; then
    fb_args+=("-o")
    skip_next=1
  else
    fb_args+=("$a")
  fi
done
(cd "${f[2]}" && BUSTER_LD_SOCKET="$FB/nonexistent.sock" "$FB/buster-ldc" "${fb_args[@]}" >/dev/null 2>&1)
cmp -s /dev/shm/4273-antigravity/hello_pie/base.out "$FB/fb.out" || { echo "MISMATCH ldc sibling fallback"; exit 1; }
echo "FALLBACK_IDENTICAL $(sha256sum "$FB/fb.out" | awk '{print $1}')"
rm -rf "$FB" /dev/shm/4273-antigravity/hello_pie
