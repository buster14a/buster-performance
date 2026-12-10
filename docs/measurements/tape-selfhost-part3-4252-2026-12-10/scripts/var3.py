#!/usr/bin/env python3
# var3.py TREE VARIANT...: G2 attribution variants of #4252 parts 2+3 on head 2b971a0e8's tree, each turning one cost off
# with a form that keeps every helper referenced (-Werror): A the per-attribute kinds update, B the per-declaration
# kinds record, R range designators, P parameters' LOCAL_PARAM bit, L __alignof__'s plain scan.
import sys
tree = sys.argv[1]
edits = {
    'A': ('src/buster/compiler/c_tape_types.c', 'attributes->kinds |= tape_attribute_kind(action);', 'attributes->kinds |= tape_attribute_kind(action) & 0u;'),
    'B': ('src/buster/compiler/c_tape_cc.c', 'const uint32_t kinds = attributes->kinds | spec->attributes.kinds;', 'const uint32_t kinds = (attributes->kinds | spec->attributes.kinds) & 0u;'),
    'R': ('src/buster/compiler/c_tape_cc.c', 'const bool ranged = tape_cc_accept(cc, TAPE_ELLIPSIS);', 'const bool ranged = false && tape_cc_accept(cc, TAPE_ELLIPSIS);'),
    'P': ('src/buster/compiler/c_tape_cc.c', '.sym = BUSTER_TAPE_LOCAL_PARAM | (', '.sym = (BUSTER_TAPE_LOCAL_PARAM & 0u) | ('),
    'L': ('src/buster/compiler/c_tape_expr.c', 'const uint32_t plain = kind == TAPE_KW_ALIGNOF ? tape_cc_alignof_plain(cc) : 0u;', 'const uint32_t plain = kind == TAPE_KW_ALIGNOF && false ? tape_cc_alignof_plain(cc) : 0u;'),
}
for v in sys.argv[2:]:
    for letter in v:
        path, old, new = edits[letter]
        full = tree + '/' + path
        s = open(full).read()
        assert s.count(old) == 1, (letter, s.count(old))
        open(full, 'w').write(s.replace(old, new))
