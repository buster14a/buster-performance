#!/usr/bin/env bash
set -euo pipefail
bin=$1; name=$2; out=$3
src=$(cd "$(dirname "$0")" && pwd)
corpus=${BUSTER_FROZEN_CORPUS:?set BUSTER_FROZEN_CORPUS}
mode=tier1; flags=()
case $name in
    git|first|order|git-tier0)
        input="$src/git-work.c"
        flags=(-DNO_OPENSSL -I"${GIT_SOURCE:?set GIT_SOURCE}" -I"${ZLIB_SOURCE:?set ZLIB_SOURCE}" -DGIT_ORDER=0)
        if [[ $name == order ]]; then flags[3]=-DGIT_ORDER=1; fi
        if [[ $name == git-tier0 ]]; then mode=tier0; fi;;
    cpu|cpu-first) input="$src/cpu-work.c";;
    sqlite|speedtest)
        input="$corpus/sqlite/sqlite3.c"
        flags=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$corpus/sqlite");;
    *) exit 2;;
esac
bash "$src/compile.sh" "$bin" "$mode" "$input" "$out" "${flags[@]}"
