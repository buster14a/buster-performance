#!/usr/bin/env python3
# Plants one of round 20's faults in c_tape_front.c (a committed tree: git checkout takes it out). Usage: plant_r20.py NAME
import sys
p = 'src/buster/compiler/c_tape_front.c'
s = open(p).read()
faults = {
    # the run's first token without the white space an empty argument before it left
    'R1': ("                    out[0].flags = (uint8_t)(out[0].flags | (carry_space ? BUSTER_FRONT_TOK_SPACE : 0u));\n                    carry_space = false;\n                    F->xbuf_count += end - k;",
           "                    carry_space = false;\n                    F->xbuf_count += end - k;"),
    # a run that starts at a ##'s right operand
    'R2': ("else if (kind < TAPE_FRONT_FIRST && pastes == 0 && !(k != 0 && F->body_kinds[body + k - 1u] == TAPE_FRONT_PASTE))",
           "else if (kind < TAPE_FRONT_FIRST && !(k != 0 && F->body_kinds[body + k - 1u] == TAPE_FRONT_PASTE && 0))"),
    # an argument's first token without the white space its parameter had in the body
    'R3': ("                    if (from == 0 && kind == TAPE_FRONT_PARAMETER)\n                    {\n                        // An argument's first token has the white space its parameter had in the body.\n                        out[0].flags = (uint8_t)((out[0].flags & ~BUSTER_FRONT_TOK_SPACE) | (flags & BUSTER_FRONT_TOK_SPACE));\n                    }\n",
           ""),
    # an item copied one token short
    'R4': ("memmove(out, items + from, (size_t)(item_count - from) * sizeof(FrontTok));",
           "memmove(out, items + from, (size_t)(item_count - from - (item_count - from > 1u ? 1u : 0u)) * sizeof(FrontTok));"),
}
old, new = faults[sys.argv[1]]
assert s.count(old) == 1, sys.argv[1]
open(p, 'w').write(s.replace(old, new))
print('planted', sys.argv[1])
