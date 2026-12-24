#!/bin/bash
# prof3.sh CORPUS ROUNDS ARM FUNCTION...: cycles by function of bin/ARM-p0, and by instruction for each FUNCTION; run it through exclusive.sh
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); corpus=$1; rounds=$2; a=$3; shift 3; W=/dev/shm/6090p; rm -rf $W; mkdir -p $W $D/out
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
rad=(-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"'
     -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../system/freetype2 -I../../system/libpng16
     -isystem ../../clang -isystem ../../system/x86_64-linux-gnu -isystem ../../system)
case $corpus in sqlite3) args=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$sqlite" "$sqlite/sqlite3.c");;
lnk) cd $D/inputs/raddebugger/build; args=("${rad[@]}" ../src/linker/lnk.c);; esac
cp $D/bin/$a-p0 $W/$a; chmod +x $W/$a; printf '#!/bin/bash\nfor i in $(seq %s); do %s -O2 "$@" -o %s/x.o; done\n' $rounds $W/$a $W > $W/run.$a; chmod +x $W/run.$a
for e in cycles:u/100003 instructions:u/200003 branch-misses:u/2003; do
    n=${e%%:*}; taskset -c 2 perf record -q -e ${e%/*} -c ${e#*/} -o $W/$a.$n.data -- $W/run.$a "${args[@]}" > $W/log 2>&1 || cat $W/log
    perf report -i $W/$a.$n.data --stdio --no-children -F period,symbol --comm $a 2>/dev/null | grep -v '^#' | grep -v '^$' > $D/out/$corpus.$a.$n.txt
    for f in "$@"; do timeout 20 perf annotate -i $W/$a.$n.data --stdio -s $f 2>/dev/null | grep -v '^\s*$' > $D/out/ann.$corpus.$a.$n.$f.txt; done
done
rm -rf $W
