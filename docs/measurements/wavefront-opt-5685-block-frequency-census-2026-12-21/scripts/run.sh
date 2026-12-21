#!/usr/bin/env bash
# buster#5685 census, end to end: run.sh BUSTER_CHECKOUT WORKDIR
# Needs clang 23 (with llvm-profdata/llvm-cov of the same version in LLVMBIN), zstd, curl, an AVX-512 host.
# raddbg.wfir is not made here: current main's B1 refuses raddbg_main.c (_Complex, #5562), so it came from B1 at
# 61e506226c9f on the 9700X (radrun-9700x.sh); its SHA-256 is in meta/sha256-and-versions.txt.
set -euo pipefail
B=$(cd "$1" && pwd)
W=$2
REC=$(cd "$(dirname "$0")/.." && pwd)
LLVMBIN=${LLVMBIN:-/usr/lib/llvm-23/bin}
mkdir -p "$W"/inp "$W"/bin "$W"/dumps "$W"/cov "$W"/out
cd "$W"

# 1. Inputs: the pinned corpus (SQLite 3.53.2), Lua 5.4.8, speedtest1.c (M0's pin), Lua's five scripts.
[ -d inp/corpus ] || bash "$B/tools/ci/fetch-corpus.sh" inp/corpus
[ -f inp/lua.tgz ] || curl -sSfL -o inp/lua.tgz https://www.lua.org/ftp/lua-5.4.8.tar.gz
echo "4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae  inp/lua.tgz" | sha256sum -c
[ -d inp/lua ] || { mkdir -p inp/lua && tar xzf inp/lua.tgz -C inp/lua --strip-components=1 --no-same-owner; }
[ -f inp/speedtest1.c ] || curl -sSfL -o inp/speedtest1.c https://raw.githubusercontent.com/sqlite/sqlite/version-3.53.2/test/speedtest1.c
echo "b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675  inp/speedtest1.c" | sha256sum -c
C=$W/inp/corpus
SQF=(-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
LUAF=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)

# 2. Harnesses: B1 with the census patch (main e5323c4), stock B2, the census tool.
[ -d census ] || { git -C "$B" worktree add --detach "$W/census" e5323c4 && git -C census apply "$REC/patches/census.patch"; }
HF=(-std=c17 -O2 -march=native -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function)
clang "${HF[@]}" -DBUSTER_WF_CENSUS=1 -Icensus/src -Icensus/tools/wavefront census/tools/wavefront/wf_opt_b1_test.c -o bin/wf_opt_b1_census -lm
clang "${HF[@]}" -Icensus/src -Icensus/tools/wavefront census/tools/wavefront/wf_opt_b2_test.c -o bin/wf_opt_b2_test
clang "${HF[@]}" -Wno-undefined-internal -Icensus/src "$REC/scripts/wf_freq_census.c" -o bin/wf_freq_census -lm

# 3. WfOptIr, per-block tokens, WFMOP1. The census build writes the same .wfir bytes as stock B1.
bin/wf_opt_b1_census --file "$C/sqlite/sqlite3.c" --dump-bin dumps/sqlite3.wfir --census-out dumps/sqlite3.census -w "-I$C/sqlite" "${SQF[@]}"
bin/wf_opt_b1_census --file inp/lua/src/lvm.c --dump-bin dumps/lvm.wfir --census-out dumps/lvm.census -w "${LUAF[@]}"
bin/wf_opt_b2_test --dump dumps/sqlite3.wfir --dump-mop dumps/sqlite3.wfmop
bin/wf_opt_b2_test --dump dumps/lvm.wfir --dump-mop dumps/lvm.wfmop

# 4. Counted programs, built from `clang -E -P` output so that every expanded token has its own line:col and coverage
#    needs no macro expansion regions. speedtest1 needs R-Tree for mix1; sqlite3VdbeExec's tokens are unchanged by it.
cd cov
clang -std=gnu17 -w "-I$C/sqlite" "${SQF[@]}" -DSQLITE_ENABLE_RTREE -E -P "$C/sqlite/sqlite3.c" -o sqlite3r_pp.c
clang -w "${LUAF[@]}" -E -P ../inp/lua/src/lvm.c -o lvm_pp.c
CF=(-O0 -fprofile-instr-generate -fcoverage-mapping -w)
clang "${CF[@]}" -std=gnu17 -c sqlite3r_pp.c -o sqlite3r_pp.o
clang -O0 -w -std=gnu17 "-I$C/sqlite" "${SQF[@]}" -DSQLITE_ENABLE_RTREE -c ../inp/speedtest1.c -o speedtest1.o
clang -fprofile-instr-generate speedtest1.o sqlite3r_pp.o -lm -o speedtest1_cov
mkdir -p luao
for f in ../inp/lua/src/*.c; do
    b=$(basename "$f" .c)
    if [ "$b" = luac ]; then continue; fi
    if [ "$b" = lvm ]; then clang "${CF[@]}" -std=gnu99 -c lvm_pp.c -o luao/lvm.o
    else clang -O0 -w "${LUAF[@]}" -c "$f" -o "luao/$b.o"; fi
done
clang -fprofile-instr-generate luao/*.o -lm -o lua_cov
d=$(mktemp -d /dev/shm/st.XXXXXX); mkdir -p "$d/tmp"
(cd "$d" && SQLITE_TMPDIR=$d/tmp LLVM_PROFILE_FILE=$W/cov/st.profraw "$W/cov/speedtest1_cov" --shrink-memory --reprepare \
    --stats --journal wal --size 5 --testset mix1 s.db > "$W/cov/st.out" 2> "$W/cov/st.err")
rm -rf "$d"
for s in arithmetic calls closures strings tables; do
    LLVM_PROFILE_FILE=$W/cov/lua_$s.profraw ./lua_cov "$B/tests/wavefront/lua/$s.lua" > "lua_$s.out"
done
"$LLVMBIN/llvm-profdata" merge -o st.profdata st.profraw
"$LLVMBIN/llvm-profdata" merge -o lua.profdata lua_*.profraw
"$LLVMBIN/llvm-cov" export -format=text -skip-functions -instr-profile st.profdata speedtest1_cov sqlite3r_pp.c > st_cov.json
"$LLVMBIN/llvm-cov" export -format=text -skip-functions -instr-profile lua.profdata lua_cov lvm_pp.c > lua_cov.json
clang -w -fsyntax-only -Xclang -dump-tokens sqlite3r_pp.c 2> sqlite3r_pp.tok
clang -w -fsyntax-only -Xclang -dump-tokens lvm_pp.c 2> lvm_pp.tok
for u in sqlite3r_pp lvm_pp; do
    clang -w -fsyntax-only -Xclang -ast-dump "$u.c" 2>/dev/null | grep -E '^\|-FunctionDecl|^`-FunctionDecl' | grep noreturn \
        | sed -E "s/.* (used |referenced )?([A-Za-z_][A-Za-z_0-9]*) '.*/\2/" | sort -u > "$u.noreturn"
done
cd ..

# 5. The census.
bin/wf_freq_census fn dumps/sqlite3.wfir dumps/sqlite3.wfmop dumps/sqlite3.census cov/sqlite3r_pp.tok cov/st_cov.json \
    sqlite3r_pp.c cov/sqlite3r_pp.noreturn sqlite3VdbeExec out/sqlite3VdbeExec
bin/wf_freq_census fn dumps/lvm.wfir dumps/lvm.wfmop dumps/lvm.census cov/lvm_pp.tok cov/lua_cov.json \
    lvm_pp.c cov/lvm_pp.noreturn luaV_execute out/luaV_execute
{
    bin/wf_freq_census touch dumps/sqlite3.wfir cov/sqlite3r_pp.noreturn sqlite3.wfir
    bin/wf_freq_census touch dumps/lvm.wfir cov/lvm_pp.noreturn lvm.wfir
    if [ -f dumps/raddbg.wfir ]; then bin/wf_freq_census touch dumps/raddbg.wfir "$REC/meta/raddbg.noreturn" raddbg.wfir; fi
} > out/touch.txt
echo "done: $W/out"
