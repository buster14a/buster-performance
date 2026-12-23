#!/bin/bash
# Plants one mistake at a time in our half (cases.c, object.h, many.c) and checks that the programs notice it: a check that
# fails, a crash, a wrong exit or a link that is refused. usage: faults.sh BUSTER WORK
here=$(cd "$(dirname "$0")" && pwd)
export here BUSTER=$1 WORK=$2
mkdir -p "$WORK"
cat > "$WORK/faults.py" <<'PY'
import sys
# name, file, what the text says, what it says instead (the first place only)
faults = [
    ("throws another class", "cases.c", 'address(RSI, "_ZTI8Derived1");', 'address(RSI, "_ZTI5Base1");'),
    ("a handler for another type", "cases.c", "cmpi32(RDX, (int32_t)first);", "cmpi32(RDX, (int32_t)any);"),
    ("no cleanup", "cases.c", "try_call_reg(RAX, pad, 0);\n        lea(RDI, RBP, -24);", "call_reg(RAX);\n        lea(RDI, RBP, -24);"),
    ("noexcept lets it out", "cases.c", "fn->closed = true;", "fn->closed = false;"),
    ("personality not through a pointer", "object.h", "0x10, 7, 0x9b,", "0x10, 7, 0x1b,"),
    ("caught types in the wrong order", "object.h", "ob_types[f->types + i - 1u];", "ob_types[f->types + f->type_count - i];"),
    ("landing pads off by one call", "object.h", "n += uleb(text + n, c->pad);", "n += uleb(text + n, c->to);"),
    ("no frame rows", "object.h", "rows, f->bare ? 0u : 8u", "rows, 0u"),
    ("the guard isn't released", "cases.c", 'call("__cxa_guard_release");', 'call("__cxa_guard_abort");'),
    ("the guard isn't given back", "cases.c", 'call("__cxa_guard_abort");', 'call("__cxa_guard_release");'),
    ("a static of our own", "cases.c", 'guarded("_Z14shared_counterv", "_ZZ14shared_countervE1c",', 'guarded("_Z14shared_counterv", "_ZGVZ14shared_countervE1c",'),
    ("offset to top", "cases.c", 'N(16), N(-16), A("_ZTI1D")', 'N(16), N(0), A("_ZTI1D")'),
    ("a base's offset in the type information", "cases.c", "N(4098)", "N(2)"),
    ("a virtual base's offset", "cases.c", 'TABLE("_ZTV1D", false, N(32),', 'TABLE("_ZTV1D", false, N(24),'),
    ("the whole object's vtable during a part", "cases.c", 'AT("_ZTC1D16_1R", 24), AT("_ZTC1D16_1R", 80)', 'AT("_ZTV1D", 80), AT("_ZTV1D", 136)'),
    ("a thunk's constant", "cases.c", "begin_bare(constant[i][0], false);\n        addi(RDI, -16);", "begin_bare(constant[i][0], false);\n        addi(RDI, -8);"),
    ("a virtual call's offset", "cases.c", 'N(-32), N(-32), N(-32), A("_ZTI1D")', 'N(-32), N(-24), N(-32), A("_ZTI1D")'),
    ("a covariant result", "cases.c", "addi(RAX, 16);\n        place(null);", "addi(RAX, 0);\n        place(null);"),
    ("the virtual base isn't destroyed", "cases.c", 'addi(RDI, 32);\n    call("_ZN1VD2Ev");', 'addi(RDI, 32);'),
    ("a virtual member's slot", "cases.c", "load(RAX, RAX, -1);", "load(RAX, RAX, 7);"),
    ("a member pointer's adjustment", "cases.c", "add(RDI, RDX);\n        mov(RAX, RSI);", "mov(RAX, RSI);"),
    ("an argument isn't freed when the call throws", "cases.c", 'store(RBP, -32, RAX);\n        lea(RDI, RBP, -16);\n        call("_Z10ours_freePv");', 'store(RBP, -32, RAX);'),
    ("the static's destructor isn't registered", "cases.c", '    call("__cxa_atexit");\n', ''),
    ("the object isn't deleted", "cases.c", 'call("_ZN3DogD1Ev");\n    load(RDI, RBP, -8);', 'call("_ZN3DogD1Ev");\n    movi(RDI, 0);'),
    ("an argument by value", "cases.c", "load(RAX, RDI, 0);\n    load32(RAX, RAX, 0);\n    leave();", "mov(RAX, RDI);\n    load32(RAX, RAX, 0);\n    leave();"),
    ("wide section numbers left out", "object.h", "wide[n] = index >= SHN_LORESERVE ? index : 0;", "wide[n] = 0;"),
]
if len(sys.argv) == 1:
    print(len(faults))
else:
    k = int(sys.argv[1])
    name, file, old, new = faults[k]
    text = open(file).read()
    assert old in text, name
    open(file, "w").write(text.replace(old, new, 1))
    print(name)
PY
one()
{
    local d=$WORK/f$1 name out status seen=
    rm -rf "$d" && mkdir -p "$d" && cp "$here"/{cases.c,many.c,object.h} "$d" && cd "$d" || return
    name=$(python3 "$WORK/faults.py" "$1") || { echo "$1 can't be planted"; return; }
    for p in cases many; do
        clang -O0 -w -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -fno-strict-aliasing -I"$BUSTER/src" -I. $p.c -o $p -lm || { echo "$name: doesn't compile"; return; }
    done
    ./cases ours.o 2> /dev/null; ./many many.o 70000 2> /dev/null
    for halves in "$WORK/theirs.o ours.o" "ours.o $WORK/theirs.o"; do
        [ -n "$seen" ] && continue
        if clang++ $halves -o a 2> log && clang++ "$WORK/many.cpp.o" many.o -o m 2>> log; then
            out=$(timeout 20 ./a 2>&1); status=$?
            [ $status -gt 128 ] && seen="killed by signal $((status - 128))"
            [ -z "$seen" ] && [ $status -ne 0 ] && seen="$(grep '^FAIL' <<< "$out" | sed 's/^FAIL //' | paste -sd';' | cut -c1-160)"
            [ -z "$seen" ] && { ./a x > /dev/null 2>&1; status=$?; [ $status -ne 7 ] && seen="the noexcept case exits $status"; }
            [ -z "$seen" ] && { timeout 20 ./m > /dev/null 2>&1; status=$?; [ $status -ne 0 ] && seen="many exits $status"; }
        else
            seen="link refused"
        fi
    done
    printf '%s\t%s\n' "$name" "${seen:-NOT NOTICED}"
    cd / && rm -rf "$d"
}
export -f one
cd "$here" && clang++ -std=c++17 -O1 -c theirs.cpp -o "$WORK/theirs.o" && clang++ -std=c++17 -O1 -c many.cpp -o "$WORK/many.cpp.o" || exit 2
printf 'planted\tnoticed\n'
seq 0 $(($(python3 "$WORK/faults.py") - 1)) | xargs -P "$(nproc)" -I{} bash -c 'one {}'
