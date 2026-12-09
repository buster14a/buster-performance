#!/bin/bash
set -e
D=$HOME/buster-fast-bench/4273-antigravity
count=0
for inp in hello_pie hello_static sqlite_o sqlite_g raddbg synth_o synth_g buster_self synthcpp_o synthcpp_g; do
  for mode in 1t mt; do
    mkdir -p /dev/shm/4273-antigravity/$inp
    for who in base wave6 buster_ld; do
      key=$who; [ "$mode" = 1t ] && key=${who}_1t
      line=$(grep -P "^$key\t" $D/lists/wave6/$inp.$mode.list)
      IFS=$'\t' read -r -a f <<< "$line"
      pin=(); [ "${f[1]}" != all ] && pin=(taskset -c "${f[1]}")
      (cd "${f[2]}" && "${pin[@]}" "${f[@]:3}" > /dev/null 2>&1)
    done
    suf=""; [ "$mode" = 1t ] && suf="_1t"
    for who in wave6 buster_ld; do
      cmp -s /dev/shm/4273-antigravity/$inp/base${suf}.out /dev/shm/4273-antigravity/$inp/${who}${suf}.out || { echo "MISMATCH $inp.$mode.$who"; exit 1; }
      h=$(sha256sum /dev/shm/4273-antigravity/$inp/${who}${suf}.out | awk '{print $1}')
      count=$((count + 1))
      echo "MATCH $count $inp.$mode.$who $h"
    done
    rm -rf /dev/shm/4273-antigravity/$inp
  done
done
echo "ALL_IDENTICAL ($count/40)"

echo "=== buster-ldc sibling fallback test ==="
FB=/dev/shm/4273-antigravity/ldc-fallback
rm -rf "$FB"
mkdir -p "$FB"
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
