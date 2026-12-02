#!/usr/bin/env python3
# Plants one of round 24's faults in front_places_append32 (c_tape_front.c). Usage: plant_r24.py FILE FAULT
import sys
path, fault = sys.argv[1], sys.argv[2]
FAULTS = {
    # places 17 to 32 of a block not written
    'Q1': ("    _mm512_storeu_si512(places + 16u, _mm512_add_epi32(_mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(packed, 1)), bases));\n    if (__builtin_expect(n > 32u, 0))",
           "    if (__builtin_expect(n > 32u, 0))"),
    # places 33 to 48 written only past 48
    'Q2': ("    if (__builtin_expect(n > 32u, 0))\n    {\n        _mm512_storeu_si512(places + 32u,", "    if (__builtin_expect(n > 48u, 0))\n    {\n        _mm512_storeu_si512(places + 32u,"),
}
old, new = FAULTS[fault]
text = open(path).read()
assert text.count(old) == 1, fault
open(path, 'w').write(text.replace(old, new))
print('planted', fault)
