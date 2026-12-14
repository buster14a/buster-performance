#!/bin/bash
set -euo pipefail
D=$HOME/buster-fast-bench/4273-speed-antigravity
RECORD=0
if [ "${1:-}" = "--record-base" ]; then RECORD=1; fi
BASE_TSV="$D/base_sha256.tsv"
if [ "$RECORD" = 1 ]; then
  : > "$BASE_TSV"
fi

count=0
for inp in hello_pie hello_static sqlite_o sqlite_g raddbg synth_o synth_g buster_self synthcpp_o synthcpp_g; do
  for mode in 1t mt; do
    mkdir -p "/dev/shm/4273-speed/$inp"
    suf=""; [ "$mode" = 1t ] && suf="_1t"
    if [ "$RECORD" = 1 ]; then
      whos=("base_comp$suf" "base_ld$suf")
    else
      whos=("cur_comp$suf" "cur_ld$suf")
    fi
    for who in "${whos[@]}"; do
      line=$(grep -P "^$who\t" "$D/lists/ab/$inp.$mode.list")
      IFS=$'\t' read -r -a f <<< "$line"
      pin=(); [ "${f[1]}" != all ] && pin=(taskset -c "${f[1]}")
      out_p="/dev/shm/4273-speed/$inp/link${suf}.out"
      rm -f "$out_p"
      (cd "${f[2]}" && "${pin[@]}" "${f[@]:3}" > /dev/null)
      h=$(sha256sum "$out_p" | awk '{print $1}')
      count=$((count + 1))
      tag="$inp.$mode.$who"
      if [ "$RECORD" = 1 ]; then
        printf '%s\t%s\n' "$tag" "$h" >> "$BASE_TSV"
      else
        base_who=${who/#cur_/base_}
        exp=$(grep -P "^$inp\.$mode\.$base_who\t" "$BASE_TSV" | awk '{print $2}')
        if [ "$h" != "$exp" ]; then
          echo "MISMATCH $tag got=$h expected=$exp" >&2
          exit 1
        fi
      fi
      echo "OK $count $tag $h"
    done
    rm -rf "/dev/shm/4273-speed/$inp"
  done
done
echo "IDENTITY_PASS ($count/40)"

if [ "$RECORD" = 0 ]; then
  FB="/dev/shm/4273-speed/ldc-fallback"
  rm -rf "$FB" && mkdir -p "$FB"
  ln -s "$D/bin/buster-ld-cur" "$FB/buster-ld"
  cp -f "$D/bin/buster-ldc-cur" "$FB/buster-ldc"
  line=$(grep -P "^cur_ld\t" "$D/lists/ab/hello_pie.mt.list")
  IFS=$'\t' read -r -a f <<< "$line"
  fb_args=()
  skip_next=0
  for a in "${f[@]:4}"; do
    if [ "$skip_next" = 1 ]; then
      fb_args+=("$FB/fb.out"); skip_next=0
    elif [ "$a" = "-o" ]; then
      fb_args+=("-o"); skip_next=1
    else
      fb_args+=("$a")
    fi
  done
  (cd "${f[2]}" && BUSTER_LD_SOCKET="$FB/nonexistent.sock" "$FB/buster-ldc" "${fb_args[@]}" >/dev/null 2>&1)
  h_fb=$(sha256sum "$FB/fb.out" | awk '{print $1}')
  exp_fb=$(grep -P "^hello_pie\.mt\.base_ld\t" "$BASE_TSV" | awk '{print $2}')
  if [ "$h_fb" != "$exp_fb" ]; then
    echo "MISMATCH fallback got=$h_fb exp=$exp_fb" >&2; exit 1
  fi
  echo "FALLBACK_PASS $h_fb"
  rm -rf "$FB"
fi
