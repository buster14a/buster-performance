#!/bin/bash
# faults14.sh: planted faults in part 14 (naked functions), each built into wt-p6's Develop compiler and checked by
# `compiler test-tape` (exit status nonzero = caught), its failing lines kept.
set -u
W=/home/user/buster/build/wt-p6; P=/home/user/buster/build/p14/faults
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
plant N1 $A '    if (cc->naked_rewind != 0)
    {' '    if (cc->naked_rewind == 2u)
    {'
plant N2 $A '        cc->naked_rewind = 0;' '        cc->naked_rewind = 1u;'
plant N3 $C '    if ((uint32_t)(cc->cp - cc->text) - cc->naked_start != cc->naked_bytes)' '    if ((uint32_t)(cc->cp - cc->text) - cc->naked_start < cc->naked_bytes)'
plant N4 $A '            ok = ok && statement.operands[i].kind == TAPE_ASM_CONSTANT;' '            ok = ok && statement.operands[i].kind != TAPE_ASM_BARRIER;'
plant N4b $A '            ok = ok && statement.operands[i].kind == TAPE_ASM_CONSTANT;' '            ok = ok && (statement.operands[i].kind == TAPE_ASM_CONSTANT || statement.operands[i].kind == TAPE_ASM_MEMORY);'
plant N5 $C '        cc->cp = cc->text + cc->naked_start + cc->naked_bytes;' '        cc->cp = cc->cp + 0u * cc->naked_bytes;'
plant N6 $E 'compiled->preserved[next].naked != 0)' 'compiled->preserved[next].naked == 2u)'
plant N7 $C '        ok = tape_cc_peek(cc, ahead) == TAPE_KW_ASM;' '        ok = tape_cc_peek(cc, ahead) == TAPE_KW_ASM || tape_cc_peek(cc, ahead) == TAPE_IDENT;'
plant N8 $C '    bool ok = cc->home_count == 0 && BUSTER_TAPE_DWARF == 0 && tape_cc_peek(cc, 0) == TAPE_LBRACE;' '    bool ok = cc->home_count == 0 && (BUSTER_TAPE_DWARF & 0) == 0 && tape_cc_peek(cc, 0) == TAPE_LBRACE;'
plant N9 $C '    cc->function_noreturn = true;' '    cc->function_noreturn = cc->naked_bytes != 0u;'
plant N10 $C '            placed->naked |= naked;' '            placed->naked |= naked & 0u;'
plant N11 $C '    cc->frame_patch = (uint32_t)(cc->cp - cc->text);
}' '    cc->frame_patch = cc->frame_patch + 0u * cc->naked_start;
}'
plant N12 $C '(placed != NULL && placed->naked != 0 ? 4u : 0u)' '(placed != NULL && placed->naked == 2u ? 4u : 0u)'
plant N13 $C '|| (naked != 0 && again && placed->naked == 0))' '|| (naked != 0 && again && placed->naked == 2u))'
plant N14 $C 'else if (naked != 0 && (!is_function || preserve_most != 0))' 'else if (naked != 0 && (preserve_most != 0))'
plant N15 $C 'else if (naked != 0 && (!is_function || preserve_most != 0))' 'else if (naked != 0 && (!is_function))'
plant N16 $C '    cc->frame_rare = 4u;
    cc->naked_start' '    cc->frame_rare |= 4u;
    cc->naked_start'
plant N17 $C '    bool ok = cc->home_count == 0 && BUSTER_TAPE_DWARF == 0' '    bool ok = (cc->home_count & 0u) == 0 && BUSTER_TAPE_DWARF == 0'
plant N18 $T '                else if (len == 5u && memcmp(name, "naked", 5u) == 0) { action = TAPE_ATTRIBUTE_NAKED; }' '                else if (len == 6u && memcmp(name, "naked", 5u) == 0) { action = TAPE_ATTRIBUTE_NAKED; }'
plant N19 $T '            rare->naked = 1;' '            rare->naked = 0;'
plant N20 $A '            cc->naked_bytes += code.size;' '            cc->naked_bytes += code.size & ~1u;'
plant N21 $C '    cc->naked_start = cc->home_push_at - 4u;' '    cc->naked_start = cc->home_push_at;'
plant N22 $C '    const bool recorded = (cc->frame_rare & 6u) != 0;' '    const bool recorded = (cc->frame_rare & 2u) != 0;'
./build.sh > $P/restore.build.log 2>&1; echo "restored build=$?"
echo faults14 done
