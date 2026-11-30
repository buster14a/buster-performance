#!/bin/bash
# The plain tape unit's machine code at the working tree against the base's: every function's bytes and relocations.
# Usage: plain-unchanged.sh BASE_TREE HEAD_TREE OUT_DIR
set -u
base="$1"; head="$2"; out="$3"
mkdir -p "$out"
CC="${CC:-clang}"   # the build's clang (build.sh's staged toolchain: LLVM 23.1.4)
FLAGS='-DCMAKE_INTDIR="Release" -g -march=native -fwrapv -funsigned-char -fno-strict-aliasing -Wall -fno-stack-protector -DBUSTER_HOST_SSP_DEFAULT=BUSTER_PREDEFINES_SSP_OFF -DBUSTER_CLANG_DEFAULT_TARGET="x86_64-unknown-linux-gnu" -DBUSTER_EXECUTABLE_UNIT -DBUSTER_HOST_STATIC=1 -ffunction-sections -O3'
for side in base head; do
    tree="${!side}"
    # (a) the unit as built; (b) the unit without its tests, whose strings and callers would differ.
    eval "$CC" $FLAGS -I"$tree/src" -fmacro-prefix-map="$tree/=" -o "$out/$side.o" -c "$tree/src/buster/compiler/c_tape.c" || exit 2
    sed '/c_tape_test\.c"/d' "$tree/src/buster/compiler/c_tape.c" > "$tree/src/buster/compiler/c_tape_notest_tmp.c"
    eval "$CC" $FLAGS -Wno-unused-function -Wno-unused-variable -Wno-unused-const-variable -I"$tree/src" -fmacro-prefix-map="$tree/=" -o "$out/$side-notest.o" -c "$tree/src/buster/compiler/c_tape_notest_tmp.c" || exit 2
    rm -f "$tree/src/buster/compiler/c_tape_notest_tmp.c"
    for v in "$side" "$side-notest"; do
        objdump -dr --no-show-raw-insn "$out/$v.o" | grep -v "file format" | sed -E 's/^ +[0-9a-f]+:\t//; s/^[0-9a-f]{16} </</' > "$out/$v.dis"
        llvm-objcopy --strip-debug "$out/$v.o" "$out/$v.stripped.o"
        size -A "$out/$v.stripped.o" | awk '{print $1, $2}' | grep -v "stripped\|^$" > "$out/$v.sizes"
    done
done
status=0
if cmp -s "$out/base-notest.dis" "$out/head-notest.dis" && cmp -s "$out/base-notest.sizes" "$out/head-notest.sizes"; then
    echo "without the tests: every function's instructions and relocations are the base's ($(grep -c '^<' "$out/head-notest.dis") functions, $(wc -l < "$out/head-notest.dis") lines)"
else
    echo "without the tests: DIFFERENT"; diff "$out/base-notest.dis" "$out/head-notest.dis" | head -40; diff "$out/base-notest.sizes" "$out/head-notest.sizes" | head; status=1
fi
# The data the code reads: every section but the code's and the notes.
for sec in .rodata .data .data.rel.ro .rodata.cst16 .rodata.cst32 .rodata.cst64 .rodata.cst8 .rodata.cst4 .rodata.str1.1 .rodata.str1.16; do
    llvm-objcopy -O binary --only-section="$sec" "$out/base-notest.stripped.o" "$out/base-sec.bin" 2>/dev/null
    llvm-objcopy -O binary --only-section="$sec" "$out/head-notest.stripped.o" "$out/head-sec.bin" 2>/dev/null
    if ! cmp -s "$out/base-sec.bin" "$out/head-sec.bin"; then echo "section $sec differs"; status=1; fi
done
# The unit as built: the functions that aren't the tests'.
python3 - "$out/base.dis" "$out/head.dis" <<'PY'
import sys,re
def funcs(path):
    d={}; name=None
    for line in open(path):
        m=re.match(r'^<(.+)>:$', line.strip())
        if m: name=m.group(1); d[name]=[]; continue
        # (A string's relocation by its section, whose numbering the tests' strings move; and not the symbol objdump
        # names beside a jump's or a call's yet unrelocated target, which is whatever local symbol has that value.)
        # A function's static object by its name without clang's number for it (tape_cc_vector_binary.ops.642).
        if line.startswith('Disassembly of section') or not line.strip(): continue
        if name is not None: d[name].append(re.sub(r'(\t[A-Za-z_][A-Za-z_0-9]*\.[A-Za-z_][A-Za-z_0-9]*)\.\d+([+-]0x)',r'\1\2',re.sub(r' <[^>]+>$','',re.sub(r'\.(rodata\.str1\.\d+|L\.str[.\d]*)[+-]0x[0-9a-f]+','.str',line.rstrip('\n')))))
    return d
a=funcs(sys.argv[1]); b=funcs(sys.argv[2])
tests=lambda n: n.startswith('tape_test_') or n.startswith('tape_debug_') or n.startswith('run_c_tape_tests') or n.startswith('c_tape_compile') or n.startswith('c_tape_try_compile')
diff=[n for n in sorted(set(a)|set(b)) if not tests(n) and a.get(n)!=b.get(n)]
print("as built: %d functions but the tests' and the entries'; %d differ%s" % (len([n for n in b if not tests(n)]), len(diff), (': '+', '.join(diff[:20])) if diff else ''))
sys.exit(1 if diff else 0)
PY
[ $? -ne 0 ] && status=1
exit $status
