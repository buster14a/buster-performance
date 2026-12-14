#!/usr/bin/env bash
# Faults planted in the table entries' change, one at a time: each is built and `test-tape` run, which must fail.
# Usage: faults.sh [BUSTER_CHECKOUT]   (the checkout must be clean; each fault is taken out again)
set -u
cd "${1:-.}"
log=$(mktemp -d)
run() {
    name=$1; file=$2; old=$3; new=$4; nth=${5:-1}
    python3 - "$file" "$old" "$new" "$nth" <<'PY'
import sys
p, old, new, nth = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
s = open(p).read()
parts = s.split(old)
assert len(parts) - 1 >= nth, (p, old, len(parts) - 1)
open(p, 'w').write(old.join(parts[:nth]) + new + old.join(parts[nth:]))
PY
    if ./build.sh --config Release > "$log/build.log" 2>&1; then
        if timeout 120 ./build/compiler test-tape > "$log/test.log" 2>&1; then echo "MISSED  $name"; else echo "caught  $name: $(grep -m1 'test-tape:' "$log/test.log" | cut -c1-140)"; fi
    else
        echo "nobuild $name"
    fi
    git checkout -q -- "$file"
}
C=src/buster/compiler/c_tape_cc.c
run "an entry of one token whatever follows it" $C "    if (after == TAPE_COMMA || after == TAPE_RBRACE)
    {
        const uint32_t word" "    if (after != TAPE_EOF)
    {
        const uint32_t word"
run "an integer constant's value" $C "*out = (TapeValue){ .type = BUSTER_TAPE_T_INT, .kind = TAPE_VALUE_IMM, .imm = (int64_t)word };" "*out = (TapeValue){ .type = BUSTER_TAPE_T_INT, .kind = TAPE_VALUE_IMM, .imm = (int64_t)word + 1 };"
run "any name taken for an enumerator" $C "else if (kind == TAPE_IDENT && cc->bindings[word].kind == TAPE_VALUE_IMM)" "else if (kind == TAPE_IDENT)"
run "the token not passed" $C "            cc->last = 0;
            cc->pos += 1;" "            cc->last = 0;"
run "an entry of one token keeps the shape of the entry before" $C "            cc->last = 0;
            cc->pos += 1;" "            cc->pos += 1;"
run "a constant an address's truth made, plain for a bit-field" $C " && (shape & BUSTER_TAPE_LAST_ADDRESS) == 0)" ")"
run "another number" $C "*out = tape_cc_number_operand(cc, cc->tape->numbers + word);" "*out = tape_cc_number_operand(cc, cc->tape->numbers + (word != 0 ? word - 1u : word));"
run "an enumerator in a table not marked used for -g" $C "            tape_value_copy(out, cc->bindings + word);
#if BUSTER_TAPE_DWARF
            tape_dwarf_enumerator_used(cc, word);
#endif" "            tape_value_copy(out, cc->bindings + word);"
run "a 4-byte unit's other fields dropped" $C "unit = (uint32_t)((unit & keep) | put);" "unit = (uint32_t)put;"
run "an 8-byte unit's other fields dropped" $C "                    unit = (unit & keep) | put;
                    memcpy(unit_bytes, &unit, 8);" "                    unit = put;
                    memcpy(unit_bytes, &unit, 8);"
run "an 8-byte unit written as four" $C "                    memcpy(unit_bytes, &unit, 8);" "                    memcpy(unit_bytes, &unit, 4);"
run "a 2-byte unit's other fields dropped" $C "unit = (uint16_t)((unit & keep) | put);" "unit = (uint16_t)put;"
run "a 1-byte unit's other fields dropped" $C "unit_bytes[0] = (uint8_t)((unit_bytes[0] & keep) | put);" "unit_bytes[0] = (uint8_t)put;"
run "a signed field's sign bit counted as room" $C "plain = field->bit_width > sign && field->bit_width - sign < 64u && ((uint64_t)v->imm >> (field->bit_width - sign)) == 0;" "plain = field->bit_width > sign && field->bit_width - sign < 64u && ((uint64_t)v->imm >> field->bit_width) == 0;"
run "every constant plain for a bit-field" $C "plain = field->bit_width > sign && field->bit_width - sign < 64u && ((uint64_t)v->imm >> (field->bit_width - sign)) == 0;" "plain = field->bit_width >= sign;"
run "a field's width one more" $C "plain = field->bit_width > sign && field->bit_width - sign < 64u && ((uint64_t)v->imm >> (field->bit_width - sign)) == 0;" "plain = field->bit_width > sign && ((uint64_t)v->imm >> (field->bit_width - sign + 1u)) == 0;"
./build.sh --config Release > "$log/build.log" 2>&1
./build/compiler test-tape | tail -2 | cut -c1-120
git status --short
