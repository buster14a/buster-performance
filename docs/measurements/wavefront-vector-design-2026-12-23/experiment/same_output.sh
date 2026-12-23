#!/bin/bash
# same_output.sh BUSTER WORK SQLITE3.C LUA_SRC: buster-wf-opt at df17369f6 and with the prototype's changes give the same object for every C file of
# tests/wavefront, for SQLite and for Lua. A file that neither compiles counts as "refused by both". Prints the counts and every difference.
here=$(cd "$(dirname "$0")" && pwd); buster=$1; work=$2; sqlite=$3; lua=$4; mkdir -p "$work/o"; cd "$work" || exit 1
flags=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
for v in base proto; do
    rm -rf "s_$v"; mkdir "s_$v"; git -C "$buster" archive df17369f6 src/buster tools/wavefront tests/wavefront | tar -xm -C "s_$v"
    [ $v = base ] || python3 "$here/proto_patch.py" "s_$v" > /dev/null || exit 1
    (cd "s_$v" && clang "${flags[@]}" -O1 -w -fno-strict-aliasing -Isrc -Itools/wavefront -mllvm -enable-ipra -fno-pie tools/wavefront/wf_opt_cc.c -o "../opt_$v" -static \
        -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start) &
done; wait
one()
{
    n=$(echo "$1" | tr / _); for v in base proto; do "./opt_$v" --wf-opt -O2 -w -I"$(dirname "$1")" -c "$1" -o "o/$n.$v.o" > /dev/null 2>&1; r[${#r[@]}]=$?; done
    if [ "${r[*]}" = "0 0" ]; then cmp -s "o/$n.base.o" "o/$n.proto.o" && echo "same" || echo "DIFFERENT $1"; elif [ "${r[0]}" != 0 ] && [ "${r[1]}" != 0 ]; then echo "refused by both"; else echo "DIFFERENT ${r[*]} $1"; fi
    rm -f "o/$n.base.o" "o/$n.proto.o"
}
export -f one
find s_base/tests/wavefront -name '*.c' | xargs -P 4 -I{} bash -c 'one {}' | sort | uniq -c | sed 's/^/fixtures:/'
find "$lua" -name '*.c' | xargs -P 4 -I{} bash -c 'one {}' | sort | uniq -c | sed 's/^/Lua:/'
one "$sqlite" | sed 's/^/sqlite3.c: /'
