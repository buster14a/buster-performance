#!/usr/bin/env python3
# mutants.py TREE: not for merge. Plants switchable faults in the calls' form with ABI records (#4317): fault n is active
# where BUSTER_MUTANT=n. Each site is a text that occurs once and its replacement, in which M("name") is the test that
# the fault of that name is active. Prints the numbered list.
import re
import sys

tree = sys.argv[1]
path = tree + '/src/buster/compiler/ir.c'
s = open(path).read()

S = [
    ('const uint64_t dwords = _bzhi_u64(UINT64_MAX, count >= BUSTER_IR_VECTOR_COUNT ? 3 * BUSTER_IR_VECTOR_COUNT : 3 * count);',
     'const uint64_t dwords = _bzhi_u64(UINT64_MAX, count >= BUSTER_IR_VECTOR_COUNT ? (M("sizes: fifteen records of sixteen") ? 45 : 3 * BUSTER_IR_VECTOR_COUNT) : 3 * count - (M("sizes: the last record unread") ? 3 : M("sizes: the last size unread") ? 1 : 0));'),
    ('const __m512i second = _mm512_maskz_loadu_epi32((__mmask16)(dwords >> 16), (dwords >> 16) != 0 ? bytes + 64 : bytes);',
     'const __m512i second = _mm512_maskz_loadu_epi32((__mmask16)(dwords >> (M("sizes: the second vector\'s lanes") ? 17 : 16)), (dwords >> 16) != 0 && !M("sizes: the second vector from the first") ? bytes + 64 : bytes);'),
    ('const __m512i third = _mm512_maskz_loadu_epi32((__mmask16)(dwords >> 32), (dwords >> 32) != 0 ? bytes + 128 : bytes);',
     'const __m512i third = _mm512_maskz_loadu_epi32((__mmask16)(dwords >> (M("sizes: the third vector\'s lanes") ? 33 : 32)), (dwords >> 32) != 0 && !M("sizes: the third vector from the first") ? bytes + 128 : bytes);'),
    ('const __m512i low = _mm512_permutex2var_epi32(first, _mm512_setr_epi32(2, 5, 8, 11, 14, 17, 20, 23, 26, 29, 0, 0, 0, 0, 0, 0), second);',
     'const __m512i low = _mm512_permutex2var_epi32(first, M("sizes: record 0\'s") ? _mm512_setr_epi32(5, 5, 8, 11, 14, 17, 20, 23, 26, 29, 0, 0, 0, 0, 0, 0) : M("sizes: record 3\'s") ? _mm512_setr_epi32(2, 5, 8, 8, 14, 17, 20, 23, 26, 29, 0, 0, 0, 0, 0, 0) : M("sizes: record 4\'s") ? _mm512_setr_epi32(2, 5, 8, 11, 17, 17, 20, 23, 26, 29, 0, 0, 0, 0, 0, 0) : M("sizes: record 5\'s") ? _mm512_setr_epi32(2, 5, 8, 11, 14, 14, 20, 23, 26, 29, 0, 0, 0, 0, 0, 0) : M("sizes: record 9\'s") ? _mm512_setr_epi32(2, 5, 8, 11, 14, 17, 20, 23, 26, 26, 0, 0, 0, 0, 0, 0) : M("sizes: the second vector\'s as the first\'s") ? _mm512_setr_epi32(2, 5, 8, 11, 14, 1, 4, 7, 10, 13, 0, 0, 0, 0, 0, 0) : _mm512_setr_epi32(2, 5, 8, 11, 14, 17, 20, 23, 26, 29, 0, 0, 0, 0, 0, 0), second);'),
    ('const __m512i high = _mm512_permutexvar_epi32(_mm512_setr_epi32(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 6, 9, 12, 15), third);',
     'const __m512i high = _mm512_permutexvar_epi32(M("sizes: record 10\'s") ? _mm512_setr_epi32(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 3, 6, 9, 12, 15) : M("sizes: record 12\'s") ? _mm512_setr_epi32(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 9, 9, 12, 15) : M("sizes: record 15\'s") ? _mm512_setr_epi32(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 6, 9, 12, 12) : _mm512_setr_epi32(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 6, 9, 12, 15), third);'),
    ('return _mm512_mask_blend_epi32((__mmask16)0xfc00, low, high);', 'return _mm512_mask_blend_epi32(M("sizes: record 10 from the second vector") ? (__mmask16)0xf800 : M("sizes: record 9 from the third vector") ? (__mmask16)0xfe00 : M("sizes: the third vector unused") ? (__mmask16)0 : (__mmask16)0xfc00, low, high);'),
    ('if (b < f->call_count && (f->calls[b].abi != 0) == records)', 'if (b < f->call_count && ((f->calls[b].abi != 0) == records || (M("call: records by the form without") && !records)))'),
    ('const bool result = records && abi->result_size != 0 ? c < f->instruction_count && f->type[c] == IR_PTR : c == BUSTER_IR_NONE;',
     'const bool result = M("call: any c") || ((records && (M("call: result in memory always") || abi->result_size != 0) && !M("call: result in memory never")) ? (M("call: result address past the rows") || c < f->instruction_count) && (M("call: result address of any type") || f->type[c < f->instruction_count ? c : 0] == IR_PTR) : c == BUSTER_IR_NONE);'),
    ('proved = callee & result & (call->result_type == f->type[i]);', 'proved = callee & (M("call: result unchecked") | result) & (call->result_type == f->type[i]);'),
    ('            if (records)\n            {', '            if (records && !M("call: records unread") && !(M("call: first records only") && p != 0))\n            {'),
    ('const __m512i sizes = ir_passed_sizes(&f->passed[abi->passed + p], remaining);', 'const __m512i sizes = ir_passed_sizes(&f->passed[abi->passed + (M("call: the first records again") ? 0 : p)], M("call: one record") ? 1 : remaining);'),
    ('failed |= held & _mm512_cmpneq_epi32_mask(sizes, _mm512_setzero_si512()) & _mm512_cmpneq_epi32_mask(type, _mm512_set1_epi32(IR_PTR));',
     'failed |= held & _mm512_cmpneq_epi32_mask(sizes, _mm512_setzero_si512()) & _mm512_cmpneq_epi32_mask(type, _mm512_set1_epi32(IR_PTR)) & (M("call: the first argument\'s record only") ? (__mmask16)1 : (__mmask16)0xffff);'),
    ('    return ir_call_rule(f, head, second, i, false) || ir_call_records_proved(f, head, second, i);', '    return ir_call_rule(f, head, second, i, false) || (M("call: with records always proved") && f->calls[f->b[i] < f->call_count ? f->b[i] : 0].abi != 0) || ir_call_records_proved(f, head, second, i);'),
    ('        suspect |= !ir_call_proved(f, head, second, calls[k]);', '        suspect |= !M("deferred: calls ignored") && !ir_call_proved(f, head, second, calls[k]);'),
]

names = []
def number(match):
    name = match.group(1).replace("\\'", "'")
    if name not in names:
        names.append(name)
    return '(ir_mutant == %d)' % (names.index(name) + 1)

wrong = [(s.count(old), old) for old, new in S if s.count(old) != 1]
for count, old in wrong:
    print(count, old, file=sys.stderr)
assert not wrong
for old, new in S:
    s = s.replace(old, re.sub(r'M\("((?:[^"\\]|\\.)*)"\)', number, new))

anchor = '// 32-bit elements by unsigned indices.'
assert s.count(anchor) == 1
s = s.replace(anchor, '''static int ir_mutant;
__attribute__((constructor)) static void ir_mutant_read(void)
{
    const char* text = getenv("BUSTER_MUTANT");
    ir_mutant = text != 0 ? atoi(text) : 0;
}

''' + anchor)
open(path, 'w').write(s)
for i, name in enumerate(names):
    print(i + 1, name)
