#!/usr/bin/env python3
# Plants one of round 19's faults in c_tape_front.c (a committed tree: git checkout takes it out). Usage: plant_r19.py NAME
import sys
p = 'src/buster/compiler/c_tape_front.c'
s = open(p).read()
faults = {
    # the line of the use taken where the engine was last, not the invocation's `)`
    'L1': ("front_int_token(F, front_line_of(F, front_line_place(F, front_position(&F->raw, &F->record_hint, close))), 0, &made[d]);",
           "front_int_token(F, front_line_of(F, F->current_end), 0, &made[d]);"),
    # a # of an argument with a name the lexer made its macro's one token, spelled as written
    'S1': ("ok = (fronts[parameter] & 0x80u) == 0 && front_raw_as_written(F, starts[parameter], ends[parameter]);",
           "ok = (fronts[parameter] & 0x80u) == 0 && (front_raw_as_written(F, starts[parameter], ends[parameter]) || ends[parameter] >= starts[parameter]);"),
    # __FILE__ the main file's, not the file being read
    'F1': ("            front_file_token(F, false, 0, &made[d]);\n        }\n        done = !F->bailed;",
           "            front_string_token(F, (const uint8_t*)F->request->input_path, (uint32_t)strlen(F->request->input_path), 0, &made[d]);\n        }\n        done = !F->bailed;"),
    # a ## of a __LINE__ taken by the plan
    'P1': ("const bool strings = (left->kind == TAPE_FRONT_DYNAMIC && (F->dynamics[left->data].flags & BUSTER_FRONT_DYNAMIC_MADE) != 0) ||\n                         (right->kind == TAPE_FRONT_DYNAMIC && (F->dynamics[right->data].flags & BUSTER_FRONT_DYNAMIC_MADE) != 0);",
           "const bool strings = (left->kind == TAPE_FRONT_DYNAMIC && (F->dynamics[left->data].flags & BUSTER_FRONT_DYNAMIC_STRING) != 0) ||\n                         (right->kind == TAPE_FRONT_DYNAMIC && (F->dynamics[right->data].flags & BUSTER_FRONT_DYNAMIC_STRING) != 0);"),
    # the argument's last token left out of its string
    'S2': ("front_stringify_raw(F, starts[parameter], ends[parameter], &made[d]);",
           "front_stringify_raw(F, starts[parameter], ends[parameter] - (ends[parameter] > starts[parameter] ? 1u : 0u), &made[d]);"),
}
old, new = faults[sys.argv[1]]
assert s.count(old) == 1, sys.argv[1]
open(p, 'w').write(s.replace(old, new))
print('planted', sys.argv[1])
