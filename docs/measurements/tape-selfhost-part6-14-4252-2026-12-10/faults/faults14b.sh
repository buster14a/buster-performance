#!/bin/bash
# faults14.sh: planted faults in part 14 (naked functions), each built into wt-p6's Develop compiler and checked by
# `compiler test-tape` (exit status nonzero = caught), its failing lines kept.
set -u
W=/home/user/buster/build/wt-r6; P=/home/user/buster/build/p14/faultsb
cd $W || exit 1
check() { # name
    local name=$1
    build/compiler test-tape > $P/$name.tt.log 2>&1; local status=$?
    local verdict=SURVIVED; [ $status != 0 ] && verdict=caught
    echo "$name $verdict (test-tape $status): $(grep -m3 -i 'naked\|failed\|wrong\|expected' $P/$name.tt.log | tr '\n' ' ' | cut -c1-400)"
}
plant() { # name file old new
    local name=$1 file=$2
    python3 - "$file" "$3" "$4" <<'PY'
import sys
p,old,new=sys.argv[1:4]
s=open(p).read()
assert s.count(old)==1, (p, old)
open(p,'w').write(s.replace(old,new))
PY
    if ./build.sh > $P/$name.build.log 2>&1; then check $name; else echo "$name build failed"; fi
    git checkout -q -- "$file"
}
A=src/buster/compiler/c_tape_asm.c; C=src/buster/compiler/c_tape_cc.c; E=src/buster/compiler/c_tape_elf.c; T=src/buster/compiler/c_tape_types.c
./build.sh > $P/base.build.log 2>&1; check base
plant P1 $A '        named = named || (cc->kinds[cc->pos + ahead] == TAPE_IDENT && cc->bindings[cc->data[cc->pos + ahead]].kind == TAPE_VALUE_LOCAL);' '        named = named || (cc->kinds[cc->pos + ahead] == TAPE_IDENT && cc->bindings[cc->data[cc->pos + ahead]].kind == TAPE_VALUE_LOCAL && cc->naked_bytes != 0u);'
plant P2 $A '    for (uint32_t ahead = 0; tape_cc_peek(cc, ahead) != TAPE_RBRACE && tape_cc_peek(cc, ahead) != TAPE_EOF; ahead += 1u)' '    for (uint32_t ahead = 0; tape_cc_peek(cc, ahead) != TAPE_SEMI && tape_cc_peek(cc, ahead) != TAPE_EOF; ahead += 1u)'
plant P3 $A '    cc->cp = cc->text + cc->naked_start;
    cc->naked_rewind = 0;' '    cc->cp += 0u * cc->naked_start;
    cc->naked_rewind = 0;'
plant N4 $A '            ok = ok && statement.operands[i].kind == TAPE_ASM_CONSTANT;' '            ok = ok && statement.operands[i].kind != TAPE_ASM_BARRIER;'
plant N4b $A '            ok = ok && statement.operands[i].kind == TAPE_ASM_CONSTANT;' '            ok = ok && (statement.operands[i].kind == TAPE_ASM_CONSTANT || statement.operands[i].kind == TAPE_ASM_MEMORY);'
./build.sh > $P/restore.build.log 2>&1; echo "restored build=$?"
echo faults14b done
