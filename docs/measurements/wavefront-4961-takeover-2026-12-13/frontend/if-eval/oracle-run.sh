#!/usr/bin/env bash
# usage: oracle-run.sh BIN COUNTS : runs an #if-oracle driver over sqlite3.c, shell.c, Lua, c-testsuite and musl, one
# process per unit; prints units that failed (an oracle mismatch aborts) and the accept/refuse counts
set -uo pipefail
b="$1"; counts="$2"
W=$HOME/buster-fast-bench/wf-4961-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
L=$HOME/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src
CT=$HOME/buster-fast-bench/wf-c-testsuite/tests/single-exec
MF="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
rm -f "$counts"; S=$(mktemp -d /dev/shm/wfor.XXXXXX)
fail=0; n=0
run() { local flags="$1"; shift; for f in "$@"; do n=$((n+1)); if ! WF_IFXO_COUNTS="$counts" "$b" -c $flags "$f" -o $S/x.o > $S/err 2>&1; then if grep -q "IFX ORACLE" $S/err; then echo "MISMATCH $f: $(grep IFX $S/err | head -2)"; fail=$((fail+1)); fi; fi; done; }
run "-w -I$C/sqlite" $C/sqlite/sqlite3.c $C/sqlite/shell.c
run "-w -DLUA_COMPAT_5_3 -DLUA_USE_LINUX" $(ls $L/*.c)
run "-w" $(ls $CT/*.c)
run "$MF" $(cat $W/musl.files)
rm -rf $S
echo "units $n, oracle mismatches $fail"
echo "accepted $(grep -c "^1 " $counts), refused $(grep -c "^0 " $counts)"
