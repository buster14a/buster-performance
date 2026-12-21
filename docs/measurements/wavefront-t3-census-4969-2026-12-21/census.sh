#!/usr/bin/env bash
# T3.1 census (#4969): wf_opt_b1_test --t3-report over sqlite3.c, Lua 5.4.8, musl 1.2.5, the RAD Debugger and buster's main.c.
# REPO: a buster checkout at the record's commit with build/wf_opt_b1_test built (see README.md);
# INPUTS: tools/ci/fetch-wavefront.sh's directory; OUT: where the rows go; MUSL_LIST, LUA_LIST: census/musl.list, census/lua.list.
set -u
: "${REPO:?}" "${INPUTS:?}" "${OUT:?}" "${MUSL_LIST:?}" "${LUA_LIST:?}"
B=$REPO/build/wf_opt_b1_test; C=$INPUTS/corpus; mkdir -p "$OUT"
$B --file $C/sqlite/sqlite3.c --t3-report $OUT/sqlite.tsv -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION > $OUT/sqlite.out 2>&1
(cd $INPUTS/lua/src && $B --batch "$LUA_LIST" --t3-report $OUT/lua.tsv -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX > $OUT/lua.out 2>&1)
MI="-I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include"
(cd $C/libc/musl/src && $B --batch "$MUSL_LIST" --t3-report $OUT/musl.tsv -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 $MI > $OUT/musl.out 2>&1)
# RAD with this host's headers (wf_gates --rad-system-headers); -D_Complex= hides clang's avx512fp16intrin.h
# _Float16 _Complex intrinsics, which B1 refuses (__STDC_NO_COMPLEX__) although nothing calls them.
R=$INPUTS/raddebugger; mkdir -p $R/build; RES=$(clang -print-resource-dir)
(cd $R/build && $B --file ../src/raddbg/raddbg_main.c --t3-report $OUT/rad.tsv -w '-D_Complex=' -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem $RES/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include > $OUT/rad.out 2>&1)
# buster's main.c: the host ISA macros host_isa.h requires, and --no-verify because the verifier refuses
# lane_test_cost_lane's LEAF flag (B1 sets it on a function that calls); the census does not read that flag.
ISA=""; for m in AES AVX AVX2 AVX512BITALG AVX512BW AVX512CD AVX512DQ AVX512F AVX512VBMI2 AVX512VBMI AVX512VL AVX512VNNI AVX512VPOPCNTDQ BMI2 BMI GFNI LZCNT POPCNT SSE4_1 SSE4_2 SSSE3 VAES XSAVE FMA F16C PCLMUL VPCLMULQDQ AVX512BF16 AVX512FP16 MOVBE SHA ADX RDRND RDSEED PRFCHW CLFLUSHOPT CLWB XSAVEC XSAVEOPT XSAVES FXSR SSE3 MMX SSE SSE2 AVX512VP2INTERSECT; do ISA="$ISA -D__${m}__=1"; done
(cd $REPO && $B --file src/buster/compiler/main.c --t3-report $OUT/compiler.tsv --no-verify -w -Isrc '-D_Complex=' $ISA > $OUT/compiler.out 2>&1)
grep -h '^\[t3\|^  ' $OUT/*.out
