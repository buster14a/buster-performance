# s2.py: the kinds table as uint32_t with OTHER flipped (an action not listed, 0, reads OTHER): no select.
import sys, re
p = sys.argv[1] + '/src/buster/compiler/c_tape_types.c'
s = open(p).read()
start = s.index("static inline uint32_t tape_attribute_kind(uint32_t action)")
end = s.index("}\n", s.index("return kind != 0 ? kind : BUSTER_TAPE_KIND_OTHER;", start)) + 2
body = s[start:end]
body2 = body.replace("static const uint16_t kinds[", "static const uint32_t kinds[")
body2 = re.sub(r"(\[TAPE_ATTRIBUTE_[A-Z_]+\] = )(BUSTER_TAPE_KIND_[A-Z_]+),", r"\1\2 ^ BUSTER_TAPE_KIND_OTHER,", body2)
body2 = body2.replace("    const uint32_t kind = kinds[action];\n    return kind != 0 ? kind : BUSTER_TAPE_KIND_OTHER;\n", "    return kinds[action] ^ BUSTER_TAPE_KIND_OTHER;\n")
assert body2 != body and "^ BUSTER_TAPE_KIND_OTHER;\n" in body2
s = s[:start] + body2 + s[end:]
open(p, 'w').write(s)
