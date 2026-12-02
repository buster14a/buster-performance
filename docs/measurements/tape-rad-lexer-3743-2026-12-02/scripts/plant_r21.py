#!/usr/bin/env python3
# Plants one of round 21's faults in front_lex_plain (c_tape_front.c). Usage: plant_r21.py FILE FAULT
import sys
path, fault = sys.argv[1], sys.argv[2]
FAULTS = {
    'D1': ("digraphs = candidates & (before_less | next_greater | (percent & _mm512_cmpeq_epi8_mask(v1, _mm512_set1_epi8(':'))));",
           "digraphs = candidates & (before_less | (percent & _mm512_cmpeq_epi8_mask(v1, _mm512_set1_epi8(':'))));"),
    'D2': ("| (uint64_t)((candidates & 1u) != 0 && p[-1] == '<');", "| (uint64_t)((candidates & 1u) != 0 && p[-1] == '!');"),
    'L1': ("                fresh = fresh_out | (line_ends >> 63);\n                at += 64;", "                fresh = fresh_out;\n                at += 64;"),
    'N1': ("(dot & next_digit);\n            const uint64_t colon", "(dot & next_digit & UINT64_C(0));\n            const uint64_t colon"),
    'D3': ("(before_less | next_greater | (percent & _mm512_cmpeq_epi8_mask(v1, _mm512_set1_epi8(':'))));", "(before_less | next_greater | (percent & _mm512_cmpeq_epi8_mask(v1, _mm512_set1_epi8(';'))));"),
    'C1': ("cover = (uint32_t)((pairs >> 63) | ((triples >> 62) & 1u)) + (uint32_t)(triples >> 63);", "cover = (uint32_t)(triples >> 63);"),
    'E1': ("letter_carry = letter >> 63;\n                cover", "letter_carry = 0;\n                cover"),
    'A1': ("            kind = _mm512_mask_mov_epi8(kind, arrow, _mm512_set1_epi8(TAPE_ARROW));\n            kind = _mm512_mask_add_epi8", "            kind = _mm512_mask_add_epi8"),
    'P1': ("const uint64_t ellipsis = dot & same & _mm512_cmpeq_epi8_mask(v2, _mm512_set1_epi8('.'));\n            const uint64_t pairs", "const uint64_t ellipsis = dot & same & _mm512_cmpeq_epi8_mask(v2, _mm512_set1_epi8('.')) & 0;\n            const uint64_t pairs"),
    'S1': ("            kind = _mm512_mask_add_epi8(kind, shift_assign, kind, _mm512_set1_epi8(TAPE_SHL_ASSIGN - TAPE_SHL));\n            kind = _mm512_mask_mov_epi8(kind, ellipsis", "            kind = _mm512_mask_mov_epi8(kind, ellipsis"),
    'W1': ("const uint32_t numbers_new = front_places_append(number_out, 0, number_starts | number_ends, at);", "const uint32_t numbers_new = front_places_append(number_out, 0, number_starts | (number_ends & ~UINT64_C(1)), at);"),
}
old, new = FAULTS[fault]
text = open(path).read()
assert text.count(old) == 1, fault
open(path, 'w').write(text.replace(old, new))
print('planted', fault)
