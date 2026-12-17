#!/usr/bin/env bash
set -euo pipefail
CORPUS="$1"
REPS="${2:-9}"
DIR=~/buster-fast-bench/census-5227-5261
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD=~/buster-fast-bench/census-5227-5261/corpora/rad/raddebugger
HDR=~/buster-fast-bench/census-5227-5261/corpora/rad/headers
mapfile -t LUA_FILES < ~/buster-fast-bench/census-5227-5261/corpora/lua33.list
mapfile -t MUSL_FILES < ~/buster-fast-bench/census-5227-5261/corpora/musl1336.list

RADF=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")

mkdir -p "$DIR/out" "$DIR/logs" /dev/shm/census5227_time/"$CORPUS" /dev/shm/census5227_census/"$CORPUS" /dev/shm/census5227_work
rm -rf /dev/shm/census5227_time/"$CORPUS"/* /dev/shm/census5227_census/"$CORPUS"/*

PAYLOAD="none"
OBJNAME="$CORPUS"
case "$CORPUS" in
  sqlite3) FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION); FILES=("$CORP/sqlite/sqlite3.c"); PAYLOAD="/dev/shm/census5227_work/sqlite3_payloads.bin" ;;
  raddbg)  FLAGS=("${RADF[@]}"); FILES=("$RAD/src/raddbg/raddbg_main.c"); OBJNAME="raddbg_main"; PAYLOAD="/dev/shm/census5227_work/raddbg_payloads.bin" ;;
  radbin)  FLAGS=("${RADF[@]}"); FILES=("$RAD/src/radbin/radbin_main.c"); OBJNAME="radbin_main" ;;
  lnk)     FLAGS=("${RADF[@]}"); FILES=("$RAD/src/linker/lnk.c"); OBJNAME="lnk" ;;
  lua)     FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c); FILES=("${LUA_FILES[@]}") ;;
  musl)    FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c); FILES=("${MUSL_FILES[@]}") ;;
  *) echo "unknown corpus: $CORPUS" >&2; exit 2 ;;
esac

# Hold 1: buster-wf-time (perf_stages 100% running + 9x rdtscp)
EXCLUSIVE_OWNER="agy-5227-5261" \
EXCLUSIVE_TITLE="M1 timing + perf_stages ($CORPUS)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5227" \
~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  META="$1"; shift
  {
    echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
  } > "$META"
  taskset -c 2 "$@"
  {
    echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
  } >> "$META"
' _ "$DIR/logs/m1_${CORPUS}_time.meta" \
  "$DIR/bin/buster-wf-time" --merkle-time "$REPS" "$OBJNAME" "/dev/shm/census5227_time/$CORPUS" "$DIR/out/m1_${CORPUS}_time.tsv" "${FLAGS[@]}" "${FILES[@]}" \
  > "$DIR/logs/m1_${CORPUS}_time.txt" 2> "$DIR/logs/m1_${CORPUS}_time.err"

# Hold 2: buster-wf-census (taint + Merkle hash + deps + payloads)
EXCLUSIVE_OWNER="agy-5227-5261" \
EXCLUSIVE_TITLE="M1 taint + Merkle census ($CORPUS)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5261" \
~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  META="$1"; shift
  {
    echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
  } > "$META"
  taskset -c 2 "$@"
  {
    echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
  } >> "$META"
' _ "$DIR/logs/m1_${CORPUS}_census.meta" \
  "$DIR/bin/buster-wf-census" --merkle-census "$OBJNAME" "/dev/shm/census5227_census/$CORPUS" "$DIR/out/m1_${CORPUS}_census.tsv" "$DIR/out/m1_${CORPUS}_deps.tsv" "$PAYLOAD" "${FLAGS[@]}" "${FILES[@]}" \
  > "$DIR/logs/m1_${CORPUS}_census.txt" 2> "$DIR/logs/m1_${CORPUS}_census.err"

# Verify 100% SHA-256 .o parity vs stock (for lnk, if __TIME__ ticked across second boundary, run same-second parity check)
check_parity() {
  local tag="$1"
  local dir="$2"
  local sdir="/dev/shm/census5227_stock/$CORPUS"
  local ok=0 bad=0
  for f in "$sdir"/*.o; do
    local b; b="$(basename "$f")"
    local h1 h2
    h1="$(sha256sum "$f" | awk '{print $1}')"
    h2="$(sha256sum "$dir/$b" | awk '{print $1}')"
    if [[ "$h1" == "$h2" ]]; then
      ok=$((ok + 1))
    else
      bad=$((bad + 1))
      echo "PARITY_MISMATCH [$CORPUS/$tag] $b: stock=$h1 probe=$h2"
    fi
  done
  echo "PARITY [$CORPUS/$tag]: $ok/$((ok + bad)) byte-identical"
  return $bad
}

if [[ "$CORPUS" == "lnk" ]]; then
  # Same-second parity check for lnk.c (__TIME__ embedded at lnk_config.c:1112)
  EXCLUSIVE_OWNER="agy-5227-5261" \
  EXCLUSIVE_TITLE="Same-second parity check (lnk)" \
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5227" \
  ~/buster-fast-bench/exclusive.sh timeout -k 5 60 bash -c '
    set -euo pipefail
    DIR=~/buster-fast-bench/census-5227-5261
    RAD=~/buster-fast-bench/census-5227-5261/corpora/rad/raddebugger
    HDR=~/buster-fast-bench/census-5227-5261/corpora/rad/headers
    RADF=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
    for try in 1 2 3; do
      # Wait until start of a fresh second (<100ms) so all 3 runs (~20ms each) land in same second
      python3 -c "import time; t=time.time(); time.sleep(max(0.0, 1.0 - (t - int(t)) + 0.01))"
      taskset -c 2 "$DIR/bin/buster-wf-cc-stock" "${RADF[@]}" "$RAD/src/linker/lnk.c" -o /dev/shm/census5227_stock/lnk/lnk.o
      taskset -c 2 "$DIR/bin/buster-wf-time" --merkle-time 1 lnk /dev/shm/census5227_time/lnk none "${RADF[@]}" "$RAD/src/linker/lnk.c" >/dev/null
      taskset -c 2 "$DIR/bin/buster-wf-census" --merkle-census lnk /dev/shm/census5227_census/lnk none none none "${RADF[@]}" "$RAD/src/linker/lnk.c" >/dev/null
      hs=$(sha256sum /dev/shm/census5227_stock/lnk/lnk.o | awk "{print \$1}")
      ht=$(sha256sum /dev/shm/census5227_time/lnk/lnk.o | awk "{print \$1}")
      hc=$(sha256sum /dev/shm/census5227_census/lnk/lnk.o | awk "{print \$1}")
      if [[ "$hs" == "$ht" && "$hs" == "$hc" ]]; then
        echo "SAME_SEC_PARITY [lnk]: try=$try sha256=$hs (100% byte-identical)"
        exit 0
      fi
    done
    echo "FAIL: lnk parity mismatch after 3 tries: stock=$hs time=$ht census=$hc" >&2
    exit 1
  '
else
  check_parity time "/dev/shm/census5227_time/$CORPUS"
  check_parity census "/dev/shm/census5227_census/$CORPUS"
fi
