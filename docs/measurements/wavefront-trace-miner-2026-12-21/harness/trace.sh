#!/usr/bin/env bash
# trace.sh UNIT OUTNAME [VARIANT [PLOAD [XLOAD]]]: trace one unit's compile and check its object against the lean driver's.
# PLOAD is an earlier run's name whose predictor state to start from, XLOAD one whose strict signatures to match ("-" for none).
# Every run has the same Pin command line, a fixed small environment and no address-space randomization, so that two
# processes lay their memory out alike: the tool's files live under fixed names in a slot directory.
set -euo pipefail
S=$(cd -- "$(dirname -- "$0")/.." && pwd)
C=$S/inputs/corpus
unit=$1; out=$2; variant=${3:-valtrace}; pload=${4:--}; xload=${5:--}
O=/dev/shm/ts/s$(printf %08d $$)
rm -rf "$O"; mkdir -p "$O" "$S/out"
: > "$O/pl"; : > "$O/xl"
[ "$pload" = - ] || cp "$S/out/$pload.pstate" "$O/pl"
[ "$xload" = - ] || cp "$S/out/$xload.xsig" "$O/xl"
RES=$(clang -print-resource-dir)
MH="-nostdinc -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/include -I$C/libc/musl/include"
SQL="-c -w $MH -I$C/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION"
LUA="-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c"
MUSL="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c"
RAD="-c -w -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I/usr/include/freetype2 -I/usr/include/libpng16 -isystem $RES/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include"
dir=$S
case "$unit" in
    sqlite3) args="$SQL $C/sqlite/sqlite3.c" ;;
    shell) args="$SQL $C/sqlite/shell.c" ;;
    lvm) args="$LUA $S/inputs/lua/src/lvm.c" ;;
    lapi) args="$LUA $S/inputs/lua/src/lapi.c" ;;
    raddbg) args="$RAD ../src/raddbg/raddbg_main.c"; dir=$S/inputs/raddebugger/build ;;
    musl:*) cp "$C/libc/musl/src/${unit#musl:}" "$C/libc/musl/src/$(dirname "${unit#musl:}")/zz_unit.c"; args="$MUSL $C/libc/musl/src/$(dirname "${unit#musl:}")/zz_unit.c" ;;
    ctest:*) args="-c -w $S/inputs/c-testsuite/tests/single-exec/${unit#ctest:}.c" ;;
    *) echo "unknown unit $unit" >&2; exit 2 ;;
esac
WF=${WF_BIN:-$S/bin/wf-cc-trace}
LEAN=${WF_LEAN:-$S/bin/wf-cc}
cd "$dir"
run() { env -i PATH=/usr/bin HOME=/root setarch x86_64 -R "$@"; }
eval "run \"$LEAN\" $args -o $O/ref.o"
eval "run \"$S/dl/sde/pinkit/pin\" -t \"$S/tool/obj-intel64/$variant.so\" -o $O/t -pload $O/pl -xload $O/xl -psave $O/ps -xsave $O/xs -- \"$WF\" $args -o $O/u.o"
cmp "$O/u.o" "$O/ref.o"
for e in sites fns summary l1i; do mv "$O/t.$e" "$S/out/$out.$e"; done
mv "$O/ps" "$S/out/$out.pstate"; mv "$O/xs" "$S/out/$out.xsig"
rm -rf "$O"
