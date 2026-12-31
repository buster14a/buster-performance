set -eu
[ "$#" = 4 ]
base=$1
head=$2
I=$3
speedtest=$4
d="$(mktemp -d)"
trap 'rm -rf -- "$d"' EXIT
sha256sum "$base" "$head" "$speedtest"
count=0
compare_files() {
    local name="$1" flag
    shift
    for flag in "" "--wf-opt"; do
        local dest="$d/$name$flag"
        "$base" -O2 $flag "$@" -o "$dest.base.o"
        "$head" -O2 $flag "$@" -o "$dest.head.o"
        cmp "$dest.base.o" "$dest.head.o"
        echo "$name -O2 $flag identical $(sha256sum < "$dest.head.o" | cut -d' ' -f1)"
        count=$((count+1))
    done
}
SQ="-c -w -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$I/corpus/sqlite"
compare_files speedtest1.c $SQ "$speedtest"
compare_files sqlite3.c $SQ "$I/corpus/sqlite/sqlite3.c"
for f in "$I"/lua/src/*.c; do compare_files "lua-$(basename "$f")" -c -w -DLUA_USE_POSIX -I"$I/lua/src" "$f"; done
R="$I/raddebugger"
compare_files radbin_main.c -c -w -std=gnu11 -I$R/src -I$R/src/third_party -I$R/local -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 $(pkg-config --cflags freetype2) $R/src/radbin/radbin_main.c
echo "$count identical"
