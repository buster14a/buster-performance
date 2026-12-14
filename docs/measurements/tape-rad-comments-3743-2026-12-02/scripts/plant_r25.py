#!/usr/bin/env python3
# Plants one of round 25's faults in the runs of plain blocks' line comments (front_lex_plain) or their call
# (c_tape_front.c). Usage: plant_r25.py FILE FAULT
import sys
path, fault = sys.argv[1], sys.argv[2]
CHECKS = "(opens | closes | splices | (backslashes >> 63) | run_out) == 0 && end - at > 64u;"
FAULTS = {
    # a comment open at a block's end isn't carried to the next block
    'C1': ("                line_carry = line_comment >> 63;\n", "                line_carry = 0;\n"),
    # the text's end isn't the general loop's: a comment at it hides the zeros past it
    'C2': (CHECKS, "(opens | closes | splices | (backslashes >> 63) | run_out) == 0;"),
    # a splice (a backslash with only white space before its newline) ends the comment at its newline
    'C3': (CHECKS, "(opens | closes | (backslashes >> 63) | run_out) == 0 && end - at > 64u;"),
    # a backslash at the block's last byte, whose newline the next block has
    'C4': (CHECKS, "(opens | closes | splices | run_out) == 0 && end - at > 64u;"),
    # a backslash and white space to the block's end
    'C5': (CHECKS, "(opens | closes | splices | (backslashes >> 63)) == 0 && end - at > 64u;"),
    # a `/*` taken as plain
    'C6': (CHECKS, "(closes | splices | (backslashes >> 63) | run_out) == 0 && end - at > 64u;"),
    # a comment open at the block's start isn't the block's
    'C7': ("            const uint64_t line_starts = (slash & next_slash) | line_carry;\n",
           "            const uint64_t line_starts = slash & next_slash;\n"),
    # a comment's letters are a word's
    'C8': ("            const uint64_t ident_all = _mm512_test_epi8_mask(code, _mm512_set1_epi8(BUSTER_FRONT_CODE_LETTER)) & ~line_comment;\n",
           "            const uint64_t ident_all = _mm512_test_epi8_mask(code, _mm512_set1_epi8(BUSTER_FRONT_CODE_LETTER));\n"),
    # the call doesn't pass the general loop's open comment in
    'C9': ("                    .line_comment = carry.line_comment,\n", "                    .line_comment = 0,\n"),
    # the call doesn't give the run's open comment back
    'C10': ("                carry.line_comment = run.line_comment;\n", ""),
    # a `*/` outside the comments taken as plain
    'C11': (CHECKS, "(opens | splices | (backslashes >> 63) | run_out) == 0 && end - at > 64u;"),
    # every `//` starts a comment, not only its line's first
    'C12': ("            const uint64_t line_firsts = line_events & ~(line_events - ((newlines << 1) | 1u)) & line_starts;\n            line_comment",
            "            const uint64_t line_firsts = line_starts;\n            line_comment"),
    # a comment's punctuators are tokens
    'C13': ("            const uint64_t punct_all = ~(ident_all | _mm512_testn_epi8_mask(code, code) | line_comment);\n",
            "            const uint64_t punct_all = ~(ident_all | _mm512_testn_epi8_mask(code, code));\n"),
    # a block's own `//` makes no comment, only one carried in
    'C14': ("        if ((slash | line_carry) != 0)\n        {\n            const uint64_t next_slash",
            "        if (line_carry != 0)\n        {\n            const uint64_t next_slash"),
    # a block with an event outside its comments taken as plain
    'C15': ("        plain = comments_plain && ((uint64_t)_mm512_movepi8_mask(_mm512_or_si512(code, v)) & ~line_comment) == 0;\n",
            "        plain = comments_plain;\n"),
    # a comment's last letter carried as a letter (an exponent's sign after it in the next block)
    'C16': ("            const uint64_t letter = _mm512_cmpeq_epi8_mask(code, _mm512_set1_epi8(BUSTER_FRONT_CODE_LETTER)) & ~line_comment;\n",
            "            const uint64_t letter = _mm512_cmpeq_epi8_mask(code, _mm512_set1_epi8(BUSTER_FRONT_CODE_LETTER));\n"),
    # a comment isn't white space for a line's first token
    'C17': ("(_mm512_testn_epi8_mask(code, code) | line_comment) & ~line_ends", "_mm512_testn_epi8_mask(code, code) & ~line_ends"),
}
old, new = FAULTS[fault]
text = open(path).read()
assert text.count(old) == 1, fault
open(path, 'w').write(text.replace(old, new))
print('planted', fault)
