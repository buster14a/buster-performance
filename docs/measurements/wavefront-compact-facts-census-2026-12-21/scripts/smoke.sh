#!/usr/bin/env bash
# One compile per corpus with the address map on: checks the command lines and prints the maps. Run under exclusive.sh.
set -euo pipefail
source "$(dirname "$0")/corpus.sh"
mkdir -p "$WORK/raw/maps"
for corpus in "$@"; do
  TMP="/dev/shm/facts_smoke_${corpus}_$$"; mkdir -p "$TMP"
  set_corpus "$corpus"
  touch /dev/shm/wf-addrmap-on
  for i in 1 2 3; do
    (cd "$RUNDIR" && env -i PATH=/usr/bin setarch x86_64 -R taskset -c 2 "$BIN/buster-wf-cc-map" "${ARGS[@]}" 2> "$WORK/raw/maps/$corpus.map$i"; echo "$corpus run$i exit $?")
  done
  rm -f /dev/shm/wf-addrmap-on
  cmp "$WORK/raw/maps/$corpus.map2" "$WORK/raw/maps/$corpus.map3" && echo "$corpus MAP_STABLE"
  wc -l "$WORK/raw/maps/$corpus.map3"
  rm -rf "$TMP"
done
