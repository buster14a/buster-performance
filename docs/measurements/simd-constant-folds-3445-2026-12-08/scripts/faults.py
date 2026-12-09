#!/usr/bin/env python3
# faults.py TREE [NAME...]: plants one fault at a time in TREE's vector folds (the patched tree), builds Develop under
# the lock and runs test-ir-optimize; writes faults/status.txt: name, build status, test status, the test's last line.
# A fault keeps every variable used, so that -Werror builds it. An entry's fourth field, where given, is which
# occurrence of the text to change (0 the first).
import subprocess, sys, os
tree = sys.argv[1]
only = sys.argv[2:]
F = "src/buster/compiler/ir_optimize_simd.c"
NEG = "_MM_FROUND_TO_NEG_INF | _MM_FROUND_NO_EXC"
POS = "_MM_FROUND_TO_POS_INF | _MM_FROUND_NO_EXC"
ZERO = "_mm512_setzero_si512()"
faults = [
 # The integer lanes.
 ("int-ordered-swapped", "const uint64_t ordered = row >= IR_ULT ? below : less;", "const uint64_t ordered = row >= IR_ULT ? less : below;"),
 ("int-ult-signed", "const uint64_t ordered = row >= IR_ULT ? below : less;", "const uint64_t ordered = row > IR_ULT ? below : less;"),
 ("int-ge-no-less", "[IR_GE] = 1, [IR_ULT] = 1, [IR_ULE] = 1, [IR_UGT] = 1, [IR_UGE] = 1 };", "[IR_GE] = 0, [IR_ULT] = 1, [IR_ULE] = 1, [IR_UGT] = 1, [IR_UGE] = 1 };"),
 ("int-lt-no-less", "takes_less[IR_PREDICATE_COUNT] = { [IR_LT] = 1,", "takes_less[IR_PREDICATE_COUNT] = { [IR_LT] = 0,"),
 ("int-ule-no-less", "[IR_GE] = 1, [IR_ULT] = 1, [IR_ULE] = 1, [IR_UGT] = 1, [IR_UGE] = 1 };", "[IR_GE] = 1, [IR_ULT] = 1, [IR_ULE] = 0, [IR_UGT] = 1, [IR_UGE] = 1 };"),
 ("int-ugt-no-equal", "[IR_ULE] = 1, [IR_UGT] = 1 };", "[IR_ULE] = 1, [IR_UGT] = 0 };"),
 ("int-le-no-equal", "{ [IR_EQ] = 1, [IR_NE] = 1, [IR_LE] = 1, [IR_GT] = 1,", "{ [IR_EQ] = 1, [IR_NE] = 1, [IR_LE] = 0, [IR_GT] = 1,"),
 ("int-eq-no-equal", "{ [IR_EQ] = 1, [IR_NE] = 1, [IR_LE] = 1, [IR_GT] = 1,", "{ [IR_EQ] = 0, [IR_NE] = 1, [IR_LE] = 1, [IR_GT] = 1,"),
 ("int-lt-takes-equal", "{ [IR_EQ] = 1, [IR_NE] = 1, [IR_LE] = 1, [IR_GT] = 1,", "{ [IR_EQ] = 1, [IR_LT] = 1, [IR_NE] = 1, [IR_LE] = 1, [IR_GT] = 1,"),
 ("int-ne-not-inverted", "inverts[IR_PREDICATE_COUNT] = { [IR_NE] = 1,", "inverts[IR_PREDICATE_COUNT] = { [IR_NE] = 0,"),
 ("int-uge-not-inverted", "[IR_UGT] = 1, [IR_UGE] = 1 };\n        result", "[IR_UGT] = 1, [IR_UGE] = 0 };\n        result"),
 ("int-le-inverted", "inverts[IR_PREDICATE_COUNT] = { [IR_NE] = 1,", "inverts[IR_PREDICATE_COUNT] = { [IR_LE] = 1, [IR_NE] = 1,"),
 ("int-lanes-all", "const uint64_t lanes = _bzhi_u64(UINT64_MAX, bits / width);", "const uint64_t lanes = _bzhi_u64(UINT64_MAX, bits / width | 64);"),
 ("int-lanes-short", "const uint64_t lanes = _bzhi_u64(UINT64_MAX, bits / width);", "const uint64_t lanes = _bzhi_u64(UINT64_MAX, bits / width - 1);"),
 ("int-predicate-any", "result = predicate < IR_PREDICATE_COUNT;", "result = predicate < IR_PREDICATE_COUNT || predicate >= IR_PREDICATE_COUNT;"),
 ("int-less-8-unsigned", "less = _mm512_cmplt_epi8_mask(a, b);", "less = _mm512_cmplt_epu8_mask(a, b);"),
 ("int-less-16-unsigned", "less = _mm512_cmplt_epi16_mask(a, b);", "less = _mm512_cmplt_epu16_mask(a, b);"),
 ("int-less-32-unsigned", "less = _mm512_cmplt_epi32_mask(a, b);", "less = _mm512_cmplt_epu32_mask(a, b);"),
 ("int-less-64-unsigned", "less = _mm512_cmplt_epi64_mask(a, b);", "less = _mm512_cmplt_epu64_mask(a, b);"),
 ("int-below-8-signed", "below = _mm512_cmplt_epu8_mask(a, b);", "below = _mm512_cmplt_epi8_mask(a, b);"),
 ("int-below-16-signed", "below = _mm512_cmplt_epu16_mask(a, b);", "below = _mm512_cmplt_epi16_mask(a, b);"),
 ("int-below-32-signed", "below = _mm512_cmplt_epu32_mask(a, b);", "below = _mm512_cmplt_epi32_mask(a, b);"),
 ("int-below-64-signed", "below = _mm512_cmplt_epu64_mask(a, b);", "below = _mm512_cmplt_epi64_mask(a, b);"),
 ("int-equal-16-bytes", "equal = _mm512_cmpeq_epi16_mask(a, b);", "equal = _mm512_cmpeq_epi8_mask(a, b);"),
 ("int-equal-64-halves", "equal = _mm512_cmpeq_epi64_mask(a, b);\n                less = _mm512_cmplt_epi64_mask(a, b);", "equal = _mm512_cmpeq_epi32_mask(a, b);\n                less = _mm512_cmplt_epi64_mask(a, b);"),
 ("int-less-reversed-32", "less = _mm512_cmplt_epi32_mask(a, b);", "less = _mm512_cmplt_epi32_mask(b, a);"),
 ("int-add-8-subtracts", "case 8: value = op == IR_ADD ? _mm512_add_epi8(a, b)", "case 8: value = op != IR_ADD ? _mm512_add_epi8(a, b)"),
 ("int-add-16-bytes", "case 16: value = op == IR_ADD ? _mm512_add_epi16(a, b)", "case 16: value = op == IR_ADD ? _mm512_add_epi8(a, b)"),
 ("int-sub-16-bytes", ": _mm512_sub_epi16(a, b); break;", ": _mm512_sub_epi8(a, b); break;"),
 ("int-add-32-words", "case 32: value = op == IR_ADD ? _mm512_add_epi32(a, b)", "case 32: value = op == IR_ADD ? _mm512_add_epi16(a, b)"),
 ("int-sub-32-words", ": _mm512_sub_epi32(a, b); break;", ": _mm512_sub_epi16(a, b); break;"),
 ("int-add-64-halves", "default: value = op == IR_ADD ? _mm512_add_epi64(a, b)", "default: value = op == IR_ADD ? _mm512_add_epi32(a, b)"),
 ("int-sub-64-halves", ": _mm512_sub_epi64(a, b); break;", ": _mm512_sub_epi32(a, b); break;"),
 ("int-sub-reversed", ": _mm512_sub_epi64(a, b); break;", ": _mm512_sub_epi64(b, a); break;"),
 ("int-mul-8-odd-is-even", "value = _mm512_mask_blend_epi8(UINT64_C(0xaaaaaaaaaaaaaaaa), even, odd);", "value = _mm512_mask_blend_epi8(UINT64_C(0xaaaaaaaaaaaaaaaa) & 0, even, odd);"),
 ("int-mul-8-even-is-odd", "value = _mm512_mask_blend_epi8(UINT64_C(0xaaaaaaaaaaaaaaaa), even, odd);", "value = _mm512_mask_blend_epi8(UINT64_C(0xffffffffffffffff), even, odd);"),
 ("int-mul-8-odd-unshifted", "_mm512_srli_epi16(b, 8)), 8);", "_mm512_srli_epi16(b, 8)), 0);"),
 ("int-mul-8-odd-low-b", "_mm512_srli_epi16(b, 8)), 8);", "_mm512_srli_epi16(b, 0)), 8);"),
 ("int-mul-16-bytes", "case 16: value = _mm512_mullo_epi16(a, b); break;", "case 16: value = _mm512_and_si512(_mm512_mullo_epi16(a, b), _mm512_set1_epi16(0xff)); break;"),
 ("int-mul-32-words", "case 32: value = _mm512_mullo_epi32(a, b); break;", "case 32: value = _mm512_mullo_epi16(a, b); break;"),
 ("int-mul-64-halves", "default: value = _mm512_mullo_epi64(a, b); break;", "default: value = _mm512_mullo_epi32(a, b); break;"),
 ("int-other-folds", "    else\n    {\n        result = false;\n    }\n    if (result)\n    {\n        _mm512_storeu_si512(output->words, value);", "    else\n    {\n        result = op != IR_ADD;\n    }\n    if (result)\n    {\n        _mm512_storeu_si512(output->words, value);"),
 # The bitwise words.
 ("bit-and-is-or", "op == IR_AND ? _mm512_and_si512(left, right)", "op == IR_AND ? _mm512_or_si512(left, right)"),
 ("bit-or-is-xor", "op == IR_OR ? _mm512_or_si512(left, right)", "op == IR_OR ? _mm512_xor_si512(left, right)"),
 ("bit-xor-is-or", "op == IR_XOR ? _mm512_xor_si512(left, right)", "op == IR_XOR ? _mm512_or_si512(left, right)"),
 ("bit-not-is-copy", "_mm512_ternarylogic_epi64(left, left, left, 0x55);", "_mm512_ternarylogic_epi64(left, left, left, 0xaa);"),
 ("bit-not-past-vector", "_mm512_storeu_si512(staged.words, _mm512_maskz_mov_epi64(words, value));", "_mm512_storeu_si512(staged.words, _mm512_maskz_mov_epi64(words | 0xff, value));"),
 ("bit-words-short", "        // Whatever the lanes: the vector's words at once, and zeros past them (a NOT's too).\n        const __mmask8 words = (1u << (bits / 64)) - 1u;", "        // Whatever the lanes: the vector's words at once, and zeros past them (a NOT's too).\n        const __mmask8 words = (1u << (bits / 64)) - 2u;"),
 # The floating lanes.
 ("float-add32-down-is-up", "_mm512_maskz_add_round_ps(valid, x, y, " + NEG, "_mm512_maskz_add_round_ps(valid, x, y, " + POS),
 ("float-sub64-down-is-up", "_mm512_maskz_sub_round_pd(lanes, x, y, " + NEG, "_mm512_maskz_sub_round_pd(lanes, x, y, " + POS),
 ("float-mul32-up-is-down", "_mm512_maskz_mul_round_ps(valid, x, y, " + POS, "_mm512_maskz_mul_round_ps(valid, x, y, " + NEG),
 ("float-div64-up-is-down", "_mm512_maskz_div_round_pd(lanes, x, y, " + POS, "_mm512_maskz_div_round_pd(lanes, x, y, " + NEG),
 ("float-add64-is-sub", "down = _mm512_castpd_si512(_mm512_maskz_add_round_pd(lanes, x, y, " + NEG + "));\n                up = _mm512_castpd_si512(_mm512_maskz_add_round_pd(", "down = _mm512_castpd_si512(_mm512_maskz_sub_round_pd(lanes, x, y, " + NEG + "));\n                up = _mm512_castpd_si512(_mm512_maskz_sub_round_pd("),
 ("float-mul32-reversed-nan", "const __m512i first = width == 32 ? _mm512_mask_blend_epi32(a_nan, b, a)", "const __m512i first = width == 32 ? _mm512_mask_blend_epi32(a_nan & 0, b, a)"),
 ("float-nan64-first-is-b", ": _mm512_mask_blend_epi64((__mmask8)a_nan, b, a);", ": _mm512_mask_blend_epi64((__mmask8)(a_nan & 0), b, a);"),
 ("float-nan-not-quieted", "const __m512i propagated = _mm512_or_si512(first, quiet);", "const __m512i propagated = _mm512_or_si512(first, _mm512_and_si512(quiet, " + ZERO + "));"),
 ("float-nan32-from-instruction", "_mm512_mask_mov_epi32(down, nan & valid, propagated)", "_mm512_mask_mov_epi32(down, nan & valid & 0, propagated)"),
 ("float-nan64-from-instruction", "_mm512_mask_mov_epi64(down, (__mmask8)(nan & valid), propagated)", "_mm512_mask_mov_epi64(down, (__mmask8)(nan & valid & 0), propagated)"),
 ("float-subnormal-operands-fold", "__mmask16 refused = subnormal & (__mmask16)~nan;", "__mmask16 refused = subnormal & (__mmask16)~nan & 0;"),
 ("float-subnormal-with-nan-refused", "__mmask16 refused = subnormal & (__mmask16)~nan;", "__mmask16 refused = subnormal & (__mmask16)~(nan & 0);"),
 ("float-subnormal32-a-only", "subnormal = (_mm512_testn_epi32_mask(a_exponent, a_exponent) & (__mmask16)~a_zero) | (_mm512_testn_epi32_mask(b_exponent, b_exponent) & (__mmask16)~b_zero);", "subnormal = (_mm512_testn_epi32_mask(a_exponent, a_exponent) & (__mmask16)~a_zero) | (_mm512_testn_epi32_mask(b_exponent, b_exponent) & (__mmask16)~b_zero & 0);"),
 ("float-subnormal64-b-only", "subnormal = (_mm512_testn_epi64_mask(a_exponent, a_exponent) & (__mmask8)~a_zero) |", "subnormal = (_mm512_testn_epi64_mask(a_exponent, a_exponent) & (__mmask8)~a_zero & 0) |"),
 ("float-zero32-is-subnormal", "subnormal = (_mm512_testn_epi32_mask(a_exponent, a_exponent) & (__mmask16)~a_zero) |", "subnormal = (_mm512_testn_epi32_mask(a_exponent, a_exponent) & (__mmask16)~(a_zero & 0)) |"),
 ("float-inexact-folds", "refused |= (inexact | tiny) & (__mmask16)~nan;", "refused |= ((inexact & 0) | tiny) & (__mmask16)~nan;"),
 ("float-tiny-folds", "refused |= (inexact | tiny) & (__mmask16)~nan;", "refused |= (inexact | (tiny & 0)) & (__mmask16)~nan;"),
 ("float-nan-lane-refused", "refused |= (inexact | tiny) & (__mmask16)~nan;", "refused |= (inexact | tiny) & (__mmask16)~(nan & 0);"),
 ("float-tiny32-subnormal-result", "tiny = (_mm512_testn_epi32_mask(down_exponent, down_exponent) & (__mmask16)~zero) | (zero & (__mmask16)~exact_zero);", "tiny = (_mm512_testn_epi32_mask(down_exponent, down_exponent) & (__mmask16)~zero & 0) | (zero & (__mmask16)~exact_zero);"),
 ("float-tiny32-flushed-zero", "tiny = (_mm512_testn_epi32_mask(down_exponent, down_exponent) & (__mmask16)~zero) | (zero & (__mmask16)~exact_zero);", "tiny = (_mm512_testn_epi32_mask(down_exponent, down_exponent) & (__mmask16)~zero) | (zero & (__mmask16)~exact_zero & 0);"),
 ("float-tiny64-subnormal-result", "tiny = (_mm512_testn_epi64_mask(down_exponent, down_exponent) & (__mmask8)~zero) | (zero & (__mmask8)~exact_zero);", "tiny = (_mm512_testn_epi64_mask(down_exponent, down_exponent) & (__mmask8)~zero & 0) | (zero & (__mmask8)~exact_zero);"),
 ("float-tiny64-flushed-zero", "tiny = (_mm512_testn_epi64_mask(down_exponent, down_exponent) & (__mmask8)~zero) | (zero & (__mmask8)~exact_zero);", "tiny = (_mm512_testn_epi64_mask(down_exponent, down_exponent) & (__mmask8)~zero) | (zero & (__mmask8)~exact_zero & 0);"),
 ("float-zero-a-unexplained", "const __mmask16 exact_zero = a_zero | b_zero | (op == IR_FDIV ? b_infinite : 0);", "const __mmask16 exact_zero = (a_zero & 0) | b_zero | (op == IR_FDIV ? b_infinite : 0);"),
 ("float-zero-b-unexplained", "const __mmask16 exact_zero = a_zero | b_zero | (op == IR_FDIV ? b_infinite : 0);", "const __mmask16 exact_zero = a_zero | (b_zero & 0) | (op == IR_FDIV ? b_infinite : 0);"),
 ("float-zero-infinite-unexplained", "const __mmask16 exact_zero = a_zero | b_zero | (op == IR_FDIV ? b_infinite : 0);", "const __mmask16 exact_zero = a_zero | b_zero | (op == IR_FDIV ? b_infinite & 0 : 0);"),
 ("float-valid-short", "const __mmask16 valid = (__mmask16)((UINT32_C(1) << (bits / width)) - 1);", "const __mmask16 valid = (__mmask16)(((UINT32_C(1) << (bits / width)) - 1) >> (bits > width));"),
 ("float-valid-all", "const __mmask16 valid = (__mmask16)((UINT32_C(1) << (bits / width)) - 1);", "const __mmask16 valid = (__mmask16)(((UINT32_C(1) << (bits / width)) - 1) | 0xffff);"),
 ("float-refused-ignored", "const bool result = (refused & valid) == 0;", "const bool result = (refused & valid & 0) == 0;"),
 ("fcmp-eq-nan", "case IR_EQ: compared = ordered & equal; break;", "case IR_EQ: compared = (ordered | nan) & equal; break;"),
 ("fcmp-ne-nan", "case IR_NE: compared = nan | (__mmask16)~equal; break;", "case IR_NE: compared = (nan & 0) | (__mmask16)~equal; break;"),
 ("fcmp-lt-zeros", "case IR_LT: compared = ordered & (__mmask16)~equal & less; break;", "case IR_LT: compared = ordered & (__mmask16)~(equal & 0) & less; break;"),
 ("fcmp-lt-nan", "case IR_LT: compared = ordered & (__mmask16)~equal & less; break;", "case IR_LT: compared = (ordered | nan) & (__mmask16)~equal & less; break;"),
 ("fcmp-le-no-equal", "case IR_LE: compared = ordered & (equal | less); break;", "case IR_LE: compared = ordered & ((equal & 0) | less); break;"),
 ("fcmp-gt-zeros", "case IR_GT: compared = ordered & (__mmask16)~equal & greater; break;", "case IR_GT: compared = ordered & (__mmask16)~(equal & 0) & greater; break;"),
 ("fcmp-ge-nan", "case IR_GE: compared = ordered & (equal | greater); break;", "case IR_GE: compared = (ordered | nan) & (equal | greater); break;"),
 ("fcmp-ge-no-equal", "case IR_GE: compared = ordered & (equal | greater); break;", "case IR_GE: compared = ordered & ((equal & 0) | greater); break;"),
 ("fcmp-other-predicate-folds", "default: refused = valid; break;", "default: refused = valid & 0; break;"),
 ("fcmp-zeros32-differ", "equal = _mm512_cmpeq_epi32_mask(a, b) | _mm512_testn_epi32_mask(either, either);", "equal = _mm512_cmpeq_epi32_mask(a, b) | (_mm512_testn_epi32_mask(either, either) & 0);"),
 ("fcmp-zeros64-differ", "equal = _mm512_cmpeq_epi64_mask(a, b) | _mm512_testn_epi64_mask(either, either);", "equal = _mm512_cmpeq_epi64_mask(a, b) | (_mm512_testn_epi64_mask(either, either) & 0);"),
 ("fcmp-less32-signed", "less = _mm512_cmplt_epu32_mask(a_key, b_key);", "less = _mm512_cmplt_epi32_mask(a_key, b_key);"),
 ("fcmp-greater64-signed", "greater = _mm512_cmpgt_epu64_mask(a_key, b_key);", "greater = _mm512_cmpgt_epi64_mask(a_key, b_key);"),
 ("fcmp-key32-negatives-unflipped", "const __m512i a_key = _mm512_xor_si512(a, _mm512_or_si512(_mm512_srai_epi32(a, 31), sign));", "const __m512i a_key = _mm512_xor_si512(a, _mm512_or_si512(_mm512_and_si512(_mm512_srai_epi32(a, 31), " + ZERO + "), sign));"),
 ("fcmp-key64-negatives-unflipped", "const __m512i b_key = _mm512_xor_si512(b, _mm512_or_si512(_mm512_srai_epi64(b, 63), sign));", "const __m512i b_key = _mm512_xor_si512(b, _mm512_or_si512(_mm512_and_si512(_mm512_srai_epi64(b, 63), " + ZERO + "), sign));"),
 ("fcmp-lanes-past-vector", "staged = _mm512_zextsi128_si512(_mm_cvtsi32_si128((int32_t)(compared & valid)));", "staged = _mm512_zextsi128_si512(_mm_cvtsi32_si128((int32_t)(compared & (valid | 0xffff))));"),
 # The fused multiply-add.
 ("fma32-down-is-up", "_mm512_maskz_fmadd_round_ps(active, x, y, z, " + NEG, "_mm512_maskz_fmadd_round_ps(active, x, y, z, " + POS),
 ("fma64-up-is-down", "_mm512_maskz_fmadd_round_pd(lanes, x, y, z, " + POS, "_mm512_maskz_fmadd_round_pd(lanes, x, y, z, " + NEG),
 ("fma32-subnormal-folds", "refused = subnormal | nan | _mm512_cmpneq_epi32_mask(down, up)", "refused = (subnormal & 0) | nan | _mm512_cmpneq_epi32_mask(down, up)"),
 ("fma32-nan-folds", "refused = subnormal | nan | _mm512_cmpneq_epi32_mask(down, up)", "refused = subnormal | (nan & 0) | _mm512_cmpneq_epi32_mask(down, up)"),
 ("fma32-inexact-folds", "refused = subnormal | nan | _mm512_cmpneq_epi32_mask(down, up)", "refused = subnormal | nan | (_mm512_cmpneq_epi32_mask(down, up) & 0)"),
 ("fma32-tiny-folds", "(_mm512_cmplt_epu32_mask(magnitude, minimum) & ~(a_zero | b_zero));", "(_mm512_cmplt_epu32_mask(magnitude, minimum) & ~(a_zero | b_zero) & 0);"),
 ("fma32-zero-refused", "(_mm512_cmplt_epu32_mask(magnitude, minimum) & ~(a_zero | b_zero));", "(_mm512_cmplt_epu32_mask(magnitude, minimum) & ~((a_zero | b_zero) & 0));"),
 ("fma32-zero-b-refused", "(_mm512_cmplt_epu32_mask(magnitude, minimum) & ~(a_zero | b_zero));", "(_mm512_cmplt_epu32_mask(magnitude, minimum) & ~(a_zero | (b_zero & 0)));"),
 ("fma64-tiny-folds", "(_mm512_cmplt_epu64_mask(magnitude, minimum) & ~(a_zero | b_zero));", "(_mm512_cmplt_epu64_mask(magnitude, minimum) & ~(a_zero | b_zero) & 0);"),
 ("fma64-zero-refused", "(_mm512_cmplt_epu64_mask(magnitude, minimum) & ~(a_zero | b_zero));", "(_mm512_cmplt_epu64_mask(magnitude, minimum) & ~((a_zero | b_zero) & 0));"),
 ("fma64-zero-a-refused", "(_mm512_cmplt_epu64_mask(magnitude, minimum) & ~(a_zero | b_zero));", "(_mm512_cmplt_epu64_mask(magnitude, minimum) & ~((a_zero & 0) | b_zero));"),
 ("fma64-subnormal-folds", "refused = subnormal | nan | _mm512_cmpneq_epi64_mask(down, up)", "refused = (subnormal & 0) | nan | _mm512_cmpneq_epi64_mask(down, up)"),
 ("fma64-nan-folds", "refused = subnormal | nan | _mm512_cmpneq_epi64_mask(down, up)", "refused = subnormal | (nan & 0) | _mm512_cmpneq_epi64_mask(down, up)"),
 ("fma64-inexact-folds", "refused = subnormal | nan | _mm512_cmpneq_epi64_mask(down, up)", "refused = subnormal | nan | (_mm512_cmpneq_epi64_mask(down, up) & 0)"),
 ("fma32-c-subnormal-folds", "(_mm512_cmplt_epu32_mask(c_magnitude, minimum) & ~c_zero);", "(_mm512_cmplt_epu32_mask(c_magnitude, minimum) & ~c_zero & 0);"),
 ("fma64-a-subnormal-folds", "(_mm512_cmplt_epu64_mask(a_magnitude, minimum) & ~a_zero) |", "(_mm512_cmplt_epu64_mask(a_magnitude, minimum) & ~a_zero & 0) |"),
 ("fma-active-short", "const __mmask16 active = (__mmask16)((UINT32_C(1) << (bits / width)) - 1);", "const __mmask16 active = (__mmask16)(((UINT32_C(1) << (bits / width)) - 1) >> (bits > width));"),
 ("fma-refused-ignored", "const bool result = (refused & active) == 0;", "const bool result = (refused & active & 0) == 0;"),
 # The numeric conversions.
 ("conv-si32-down-is-up", "_mm512_cvt_roundepi32_ps(source, down)", "_mm512_cvt_roundepi32_ps(source, up)"),
 ("conv-ui32-up-is-down", "_mm512_cvt_roundepu32_ps(source, up)", "_mm512_cvt_roundepu32_ps(source, down)"),
 ("conv-si64-up-is-down", "_mm512_cvt_roundepi64_pd(source, up)", "_mm512_cvt_roundepi64_pd(source, down)"),
 ("conv-ui64-down-is-up", "_mm512_cvt_roundepu64_pd(source, down)", "_mm512_cvt_roundepu64_pd(source, up)"),
 ("conv-ui32-is-signed", "signed_integer ? _mm512_cvt_roundepi32_ps(source, down) : _mm512_cvt_roundepu32_ps(source, down);\n            const __m512 upper = signed_integer ? _mm512_cvt_roundepi32_ps(source, up) : _mm512_cvt_roundepu32_ps(source, up);", "signed_integer ? _mm512_cvt_roundepi32_ps(source, down) : _mm512_cvt_roundepi32_ps(source, down);\n            const __m512 upper = signed_integer ? _mm512_cvt_roundepi32_ps(source, up) : _mm512_cvt_roundepi32_ps(source, up);"),
 ("conv-signed-swapped", "const bool signed_integer = op == IR_SITOFP || op == IR_FPTOSI;", "const bool signed_integer = op == IR_SITOFP || op == IR_FPTOUI;"),
 ("conv-to-float-swapped", "const bool to_float = op == IR_SITOFP || op == IR_UITOFP;", "const bool to_float = op == IR_SITOFP || op == IR_FPTOUI;"),
 ("conv-f32-zero-refused", "const __mmask16 nonzero = _mm512_test_epi32_mask(source, _mm512_set1_epi32(INT32_MAX));", "const __mmask16 nonzero = _mm512_test_epi32_mask(source, _mm512_set1_epi32(INT32_MAX)) | 0xffff;"),
 ("conv-f64-zero-refused", "const __mmask8 nonzero = _mm512_test_epi64_mask(source, _mm512_set1_epi64(INT64_MAX));", "const __mmask8 nonzero = _mm512_test_epi64_mask(source, _mm512_set1_epi64(INT64_MAX)) | 0xff;"),
 ("conv-f32-inexact-folds", "inexact = nonzero & _mm512_cmpneq_epi32_mask(source, _mm512_castps_si512(round_trip));", "inexact = nonzero & _mm512_cmpneq_epi32_mask(source, _mm512_castps_si512(round_trip)) & 0;"),
 ("conv-f64-inexact-folds", "inexact = nonzero & _mm512_cmpneq_epi64_mask(source, _mm512_castpd_si512(round_trip));", "inexact = nonzero & _mm512_cmpneq_epi64_mask(source, _mm512_castpd_si512(round_trip)) & 0;"),
 ("conv-ui32-back-up", ": _mm512_cvt_roundepu32_ps(converted, truncate);", ": _mm512_cvt_roundepu32_ps(converted, up);"),
 ("conv-ui64-back-up", ": _mm512_cvt_roundepu64_pd(converted, truncate);", ": _mm512_cvt_roundepu64_pd(converted, up);"),
 ("conv-si32-back-up", "signed_integer ? _mm512_cvt_roundepi32_ps(converted, truncate)", "signed_integer ? _mm512_cvt_roundepi32_ps(converted, up)"),
 ("conv-i32-inexact-folds", "inexact = _mm512_cmpneq_epi32_mask(converted, _mm512_castps_si512(upper));", "inexact = _mm512_cmpneq_epi32_mask(converted, _mm512_castps_si512(upper)) & 0;"),
 ("conv-i64-inexact-folds", "inexact = _mm512_cmpneq_epi64_mask(converted, _mm512_castpd_si512(upper));", "inexact = _mm512_cmpneq_epi64_mask(converted, _mm512_castpd_si512(upper)) & 0;"),
 ("conv-lanes-short", "const __mmask16 lanes = (__mmask16)((UINT32_C(1) << (bits / width)) - 1);\n    const bool result = (inexact & lanes) == 0;", "const __mmask16 lanes = (__mmask16)(((UINT32_C(1) << (bits / width)) - 1) >> (bits > width));\n    const bool result = (inexact & lanes) == 0;"),
 ("conv-refused-ignored", "const bool result = (inexact & lanes) == 0;", "const bool result = (inexact & lanes & 0) == 0;"),
]
names = [f[0] for f in faults]
assert len(set(names)) == len(names)
# FAULTS_LOCAL=1: a machine of the session's own, with no lock to take (correctness only, no timing).
lock = "env" if os.environ.get("FAULTS_LOCAL") == "1" else os.path.expanduser("~/buster-fast-bench/exclusive.sh")
env = dict(os.environ, EXCLUSIVE_OWNER="claude-epic-3445", EXCLUSIVE_TITLE="Phase C/D scalar-route work #2924", EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/3445")
os.makedirs("faults", exist_ok=True)
path = os.path.join(tree, F)
original = open(path).read()
check = "--check" in only
status = open("faults/status.txt", "a")
try:
    for fault in faults:
        name, old, new = fault[0], fault[1], fault[2]
        if original.count(old) != 1:
            print("%s: the text occurs %d times" % (name, original.count(old)), flush=True)
            continue
        if check or (only and name not in only):
            continue
        open(path, "w").write(original.replace(old, new))
        build = subprocess.run([lock, "timeout", "-k", "5", "560", "./build.sh"], cwd=tree, env=env, stdout=open("faults/%s-build.log" % name, "w"), stderr=subprocess.STDOUT)
        line = "%s build=%d" % (name, build.returncode)
        if build.returncode == 0:
            test = subprocess.run([lock, "timeout", "-k", "5", "300", "./build/compiler", "test-ir-optimize"], cwd=tree, env=env, stdout=open("faults/%s-test.log" % name, "w"), stderr=subprocess.STDOUT)
            last = [l for l in open("faults/%s-test.log" % name, errors="replace").read().splitlines() if not l.startswith(("exclusive", "  title", "  link"))][-1:]
            line += " test=%d %s" % (test.returncode, last[0] if last else "")
        else:
            line += " BUILD FAILED"
        status.write(line + "\n"); status.flush()
finally:
    open(path, "w").write(original)
print("done", flush=True)
