#!/usr/bin/env python3
# Plants one of round 22's faults in front_lex_numbers (c_tape_front.c). Usage: plant_r22.py FILE FAULT
import sys
path, fault = sys.argv[1], sys.argv[2]
FAULTS = {
    # a hexadecimal letter's nibble one short
    'H1': ("hex = _mm512_mask_add_epi8(tail_digits, letters, tail_letters, _mm512_set1_epi8(10));", "hex = _mm512_mask_add_epi8(tail_digits, letters, tail_letters, _mm512_set1_epi8(9));"),
    # seven hexadecimal digits taken, though the eight bytes hold six
    'H2': ("_mm512_sub_epi64(lengths, _mm512_set1_epi64(3)), _mm512_set1_epi64(5));", "_mm512_sub_epi64(lengths, _mm512_set1_epi64(3)), _mm512_set1_epi64(6));"),
    # a leading zero taken as decimal (an octal int's value)
    'Z1': ("const __mmask8 decimal = lanes & short_enough & all_decimal & (__mmask8)~leading_zero;", "const __mmask8 decimal = lanes & short_enough & all_decimal & (__mmask8)~(leading_zero & 0);"),
    # nine decimal digits taken
    'D9': ("const __mmask8 short_enough = _mm512_cmple_epu64_mask(lengths, _mm512_set1_epi64(8));", "const __mmask8 short_enough = _mm512_cmple_epu64_mask(lengths, _mm512_set1_epi64(9));"),
    # the nibbles' pairs in the wrong order
    'M1': ("hex = _mm512_maddubs_epi16(hex, _mm512_set1_epi16(0x0110));", "hex = _mm512_maddubs_epi16(hex, _mm512_set1_epi16(0x1001));"),
    # a suffix's letter taken as a hexadecimal digit's place (the inside test one byte long)
    'I1': ("const __mmask64 hex_inside = _mm512_cmplt_epu8_mask(byte_places, _mm512_sub_epi8(length_bytes, _mm512_set1_epi8(2)));", "const __mmask64 hex_inside = _mm512_cmplt_epu8_mask(byte_places, _mm512_sub_epi8(length_bytes, _mm512_set1_epi8(3)));"),
    # the last lane of a group of eight dropped from the taken ones (its kind left a mark)
    'L8': ("const __mmask8 taken = decimal | hexadecimal;", "const __mmask8 taken = (decimal | hexadecimal) & 0x7f;"),
}
old, new = FAULTS[fault]
text = open(path).read()
assert text.count(old) == 1, fault
open(path, 'w').write(text.replace(old, new))
print('planted', fault)
