#!/usr/bin/env bash
# Faults planted in the mapped files and in the bit-field store's word, one at a time: each is built and `test-tape`
# run, which must fail. Usage: faults.sh [BUSTER_CHECKOUT]   (the checkout must be clean; each fault is taken out again)
set -u
cd "${1:-.}"
if [ -n "$(git status --short)" ]; then echo "the checkout has changes: commit them first"; exit 1; fi
log=$(mktemp -d)
run() {
    name=$1; file=$2; old=$3; new=$4
    python3 - "$file" "$old" "$new" <<'PY'
import sys
p, old, new = sys.argv[1], sys.argv[2], sys.argv[3]
s = open(p).read()
assert s.count(old) == 1, (p, old, s.count(old))
open(p, 'w').write(s.replace(old, new))
PY
    if ./build.sh --config Release > "$log/build.log" 2>&1; then
        if timeout 300 ./build/compiler test-tape > "$log/test.log" 2>&1; then echo "MISSED  $name"; else echo "caught  $name: $(grep -m1 'test-tape:' "$log/test.log" | cut -c1-150)"; fi
    else
        echo "nobuild $name"
    fi
    git checkout -q -- "$file"
}
F=src/buster/compiler/c_tape_front.c
C=src/buster/compiler/c_tape_cc.c
X=src/buster/compiler/c_tape_x86.c
run "a mapped file a byte short" $F "            F->infos[info_index].text_length = (uint32_t)length;
            F->infos[info_index].loaded = 1;
        }
        else" "            F->infos[info_index].text_length = (uint32_t)length - 1u;
            F->infos[info_index].loaded = 1;
        }
        else"
run "the mapped files' floor left where it was" $F "            F->heap_limit = at - BUSTER_TAPE_PAGE;
            F->infos[info_index].text = (uint32_t)at;" "            F->infos[info_index].text = (uint32_t)at;"
run "a mapped file's text a page off" $F "            F->infos[info_index].text = (uint32_t)at;" "            F->infos[info_index].text = (uint32_t)(at + BUSTER_TAPE_PAGE);"
run "a file mapped from its second page" $F "MAP_PRIVATE | MAP_FIXED | MAP_POPULATE, fd, 0) != MAP_FAILED;" "MAP_PRIVATE | MAP_FIXED | MAP_POPULATE, fd, (off_t)BUSTER_TAPE_PAGE) != MAP_FAILED;"
run "a mapped file's padding left out of its room" $F "    const uint64_t reserve = ((length + BUSTER_FRONT_TEXT_PAD + BUSTER_TAPE_PAGE - 1u) & ~(BUSTER_TAPE_PAGE - 1u)) + BUSTER_TAPE_PAGE;" "    const uint64_t reserve = ((length + BUSTER_TAPE_PAGE - 1u) & ~(BUSTER_TAPE_PAGE - 1u));"
run "a constant's kind in the register's byte" $X "_mm_set_epi64x(imm, (int64_t)((uint64_t)type | ((uint64_t)TAPE_VALUE_IMM << 32)))" "_mm_set_epi64x(imm, (int64_t)((uint64_t)type | ((uint64_t)TAPE_VALUE_IMM << 40)))"
run "a constant's halves swapped" $X "_mm_set_epi64x(imm, (int64_t)((uint64_t)type | ((uint64_t)TAPE_VALUE_IMM << 32)))" "_mm_set_epi64x((int64_t)((uint64_t)type | ((uint64_t)TAPE_VALUE_IMM << 32)), imm)"
run "a number's type dropped" $C "            tape_value_store_imm(out, number.type, number.imm);" "            tape_value_store_imm(out, BUSTER_TAPE_T_INT, number.imm);"
run "the word's shift without the unit's place in it" $C "                    const uint32_t shift = lead * 8u;" "                    const uint32_t shift = 0u;"
run "a unit across a word's end taken by the word" $C "                if (lead + field->size <= 8u)" "                if (lead + field->size <= 9u)"
run "the word's other bytes cleared" $C "                    word = (word & ~((mask << field->bit_offset) << shift)) | (put << shift);" "                    word = put << shift;"
./build.sh --config Release > "$log/build.log" 2>&1
./build/compiler test-tape | tail -2 | cut -c1-120
git status --short
