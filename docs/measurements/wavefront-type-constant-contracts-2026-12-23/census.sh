#!/bin/bash
# The census over the corpora of buster's tools/wavefront/wf_bench_corpora.c, with its flags, and over the engine itself.
# usage: census.sh CENSUS INPUTS BUSTER > census.tsv   (INPUTS: what tools/ci/fetch-pinned.c's `wavefront` wrote; absolute paths)
census=$1; inputs=$2; buster=$3; c=$inputs/corpus
printf 'unit\terrors\tunknown\tdeclared types\tdeclared rows\ttypes\trows\tfile names\twith a row\tblock names\twith a row\tmembers\twith a row\tparameters\twith a row\tfile declarations\twith a row\tserved by the first name\tenum\taligned\tmay_alias\tatomic\tzero_array\tpointers\tqualifiers\tbehind\tqualified_row\tpointer_to_row\tarray_of_row\treturns_row\tnames declared again\tblock externs\n'
for u in sqlite3 shell; do "$census" sqlite/$u $c/sqlite/$u.c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$c/sqlite; done
for u in "$inputs"/lua/src/*.c; do b=$(basename "$u" .c); [ "$b" = luac ] || "$census" "lua/$b" "$u" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX; done
m=$c/libc/musl
for u in $m/src/*/*.c $m/src/*/x86_64/*.c $m/src/malloc/mallocng/*.c; do
    "$census" "musl/${u#"$m/src/"}" "$u" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$m/arch/x86_64 -I$m/arch/generic -I$c/musl-generated/obj/src/internal \
        -I$m/src/include -I$m/src/internal -I$c/musl-generated/obj/include -I$m/include 2>/dev/null
done
cd "$inputs/raddebugger/build" || exit 1
read -r -a freetype <<< "$(pkg-config --cflags freetype2)"
for u in metagen/metagen_main raddbg_server/raddbg_server_main radbin/radbin_main linker/lnk raddbg/raddbg_main; do
    [ -f "../src/$u.c" ] && "$census" "rad/$u" "../src/$u.c" -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 \
        '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local "${freetype[@]}" \
        -isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include
done
cd "$buster" || exit 1
mapfile -d '' -t host < <(BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
"$census" engine/buster-wf-cc tools/wavefront/wf_cc.c -w "${host[@]}" -Isrc
"$census" engine/buster-wf-opt tools/wavefront/wf_opt_cc.c -w "${host[@]}" -Isrc
