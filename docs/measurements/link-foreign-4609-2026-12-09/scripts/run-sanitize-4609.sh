#!/bin/bash
set -euo pipefail
D=$HOME/buster-fast-bench/4609-antigravity
OUT=$D/results/sanitize
TMP=$D/tmp
mkdir -p "$OUT" "$TMP"
rm -f "$OUT/address.test-lanes.tmp.log"
export EXCLUSIVE_OWNER=antigravity-4609
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4609
cd "$D/repo"

ID_LOG=$D/results/tests/identity-40.log

for sanitizer in address thread; do
  comp_bin="$D/repo/build/cmake/native-${sanitizer}-O3/Release/compiler"
  ld_bin="$D/repo/build/cmake/native-${sanitizer}-O3/Release/buster-ld"

  EXCLUSIVE_TITLE="4609 $sanitizer compiler build" BUSTER_SANITIZER=$sanitizer ~/buster-fast-bench/exclusive.sh timeout -k 15 1500 ./build.sh --config Release > "$OUT/${sanitizer}.compiler.build.log" 2>&1
  sleep 1

  EXCLUSIVE_TITLE="4609 $sanitizer buster-ld build" BUSTER_SANITIZER=$sanitizer ~/buster-fast-bench/exclusive.sh timeout -k 15 600 ./build.sh --config Release --target buster-ld > "$OUT/${sanitizer}.buster_ld.build.log" 2>&1
  sleep 1

  EXCLUSIVE_TITLE="4609 $sanitizer unit tests" TMPDIR="$TMP" ~/buster-fast-bench/exclusive.sh timeout -k 15 600 bash -c "
set -e
echo '=== test-link ==='
'$comp_bin' test-link
echo '=== test-executable ==='
'$comp_bin' test-executable
" > "$OUT/${sanitizer}.unit.log" 2>&1
  echo "SAN_${sanitizer}_UNIT_OK"
  sleep 1

  EXCLUSIVE_TITLE="4609 $sanitizer test-foreign" TMPDIR="$TMP" ~/buster-fast-bench/exclusive.sh timeout -k 15 900 "$comp_bin" test-foreign --cross-check > "$OUT/${sanitizer}.foreign.log" 2>&1
  echo "SAN_${sanitizer}_FOREIGN_OK"
  sleep 1

  for wl in synth_g buster_self; do
    expected_sha=$(awk -v tag="${wl}.mt.buster_ld" '$3 == tag { print $4; exit }' "$ID_LOG")
    [ -n "$expected_sha" ] || { echo "missing expected sha for ${wl}.mt.buster_ld"; exit 1; }
    line=$(grep -P "^cur\t" "$D/lists/${wl}.mt.list")
    IFS=$'\t' read -r -a f <<< "$line"
    san_out="/dev/shm/4609-antigravity/san/${wl}.out"
    ld_args=()
    skip=0
    for a in "${f[@]:3}"; do
      if [ "$skip" = 1 ]; then
        ld_args+=("$san_out")
        skip=0
      elif [ "$a" = "-o" ]; then
        ld_args+=("-o")
        skip=1
      else
        ld_args+=("$a")
      fi
    done
    ld_args[0]="$ld_bin"
    EXCLUSIVE_TITLE="4609 $sanitizer $wl.mt" TMPDIR="$TMP" ~/buster-fast-bench/exclusive.sh timeout -k 15 600 bash -c '
set -e
mkdir -p /dev/shm/4609-antigravity/san
trap "rm -rf /dev/shm/4609-antigravity/san" EXIT
(cd "$1" && "${@:2}")
got_sha=$(sha256sum "'"$san_out"'" | awk "{print \$1}")
echo "expected='"$expected_sha"' got=$got_sha"
[ "$got_sha" = "'"$expected_sha"'" ]
' _ "${f[2]}" "${ld_args[@]}" > "$OUT/${sanitizer}.${wl}_mt.log" 2>&1
    echo "SAN_${sanitizer}_${wl}_OK"
    sleep 1
  done
done

EXCLUSIVE_TITLE="4609 republish Release" ~/buster-fast-bench/exclusive.sh timeout -k 15 120 ./build.sh --config Release > "$OUT/republish-release.log" 2>&1
rm -rf "$TMP"
echo "SANITIZE_ALL_OK"
