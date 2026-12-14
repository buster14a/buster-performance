#!/usr/bin/env python3
# mutants.py TREE: not for merge. Plants switchable faults in the forms of the rows the verifier's deferred pass has no
# loop form for (#4317): fault n is active where BUSTER_MUTANT=n. Each site is a text that occurs once and its
# replacement, in which M("name") is the test that the fault of that name is active. Prints the numbered list.
import re
import sys

tree = sys.argv[1]
path = tree + '/src/buster/compiler/ir.c'
s = open(path).read()
FULL = '(__mmask16)0xffff'
NONE = '(__mmask16)0'

S = [
    # ir_check_rest: the columns
    ('__mmask16 bad = _mm512_cmpge_epu32_mask(type, _mm512_set1_epi32(IR_TYPE_COUNT)) | (__mmask16)~_mm512_test_epi32_mask(descriptor, _mm512_sllv_epi32(one, type));',
     '__mmask16 bad = (M("rest: type past the last") ? NONE : _mm512_cmpge_epu32_mask(type, _mm512_set1_epi32(IR_TYPE_COUNT))) | (M("rest: any result type") ? NONE : (__mmask16)~_mm512_test_epi32_mask(descriptor, _mm512_sllv_epi32(one, type)));'),
    ('bad |= _mm512_testn_epi32_mask(fields, one) & _mm512_cmpneq_epi32_mask(a, none);', 'bad |= M("rest: unused a") ? NONE : _mm512_testn_epi32_mask(fields, one) & _mm512_cmpneq_epi32_mask(a, none);'),
    ('bad |= _mm512_testn_epi32_mask(fields, _mm512_set1_epi32(2)) & _mm512_cmpneq_epi32_mask(b, none);', 'bad |= M("rest: unused b") ? NONE : _mm512_testn_epi32_mask(fields, _mm512_set1_epi32(2)) & _mm512_cmpneq_epi32_mask(b, none);'),
    ('bad |= _mm512_testn_epi32_mask(fields, _mm512_set1_epi32(4)) & _mm512_cmpneq_epi32_mask(c, none);', 'bad |= M("rest: unused c") ? NONE : _mm512_testn_epi32_mask(fields, _mm512_set1_epi32(4)) & _mm512_cmpneq_epi32_mask(c, none);'),
    ('const __mmask16 valid_a = use_a & _mm512_cmplt_epu32_mask(a, limit);', 'const __mmask16 valid_a = use_a & (M("rest: a past the function") ? FULL : _mm512_cmplt_epu32_mask(a, limit));'),
    ('const __mmask16 valid_b = use_b & _mm512_cmplt_epu32_mask(b, limit);', 'const __mmask16 valid_b = use_b & (M("rest: b past the function") ? FULL : _mm512_cmplt_epu32_mask(b, limit));'),
    ('bad |= use_b & (_mm512_cmpeq_epi32_mask(tb, zero) | _mm512_cmpge_epu32_mask(tb, _mm512_set1_epi32(IR_TYPE_COUNT)));',
     'bad |= use_b & ((M("rest: b without a type") ? NONE : _mm512_cmpeq_epi32_mask(tb, zero)) | (M("rest: b of a type past the last") ? NONE : _mm512_cmpge_epu32_mask(tb, _mm512_set1_epi32(IR_TYPE_COUNT))));'),
    ('const uint32_t base = start + count > 2 * 64 ? start + count - 2 * 64 : 0;\n    const __m512i types_low = base == 0 ? head : _mm512_loadu_si512(f->type + base);\n    const __m512i types_high = base == 0 ? second : _mm512_loadu_si512(f->type + base + 64);\n    const __m512i ta = ir_operand_types(f, types_low, types_high, head, second, base, a, valid_a);',
     'const uint32_t base = start + count > 2 * 64 ? start + count - 2 * 64 : 0;\n    const __m512i types_low = base == 0 ? head : _mm512_loadu_si512(f->type + base);\n    const __m512i types_high = base == 0 ? second : _mm512_loadu_si512(f->type + base + 64);\n    const __m512i ta = ir_operand_types(f, types_low, types_high, head, second, M("rest: window one row early") && base != 0 ? base - 1 : base, a, valid_a);'),
    # the metadata
    ('const __mmask16 plain = _mm512_cmpeq_epi32_mask(_mm512_or_si512(flags, align), zero);', 'const __mmask16 plain = _mm512_cmpeq_epi32_mask(M("rest: plain with flags") ? align : M("rest: plain with an alignment") ? flags : _mm512_or_si512(flags, align), zero);'),
    ('const __mmask16 hinted = _mm512_cmpeq_epi32_mask(flags, one) & _mm512_cmpeq_epi32_mask(align, zero);',
     'const __mmask16 hinted = (M("rest: any hint") ? FULL : _mm512_cmpeq_epi32_mask(flags, one)) & (M("rest: hinted with an alignment") ? FULL : _mm512_cmpeq_epi32_mask(align, zero));'),
    ('const __mmask16 ordered = _mm512_test_epi32_mask(_mm512_srlv_epi32(_mm512_mask_blend_epi32(load, _mm512_set1_epi32(0x29), _mm512_set1_epi32(0x27)), order), one);',
     'const __mmask16 ordered = M("rest: any order") ? FULL : _mm512_test_epi32_mask(_mm512_srlv_epi32(_mm512_mask_blend_epi32(M("rest: orders swapped") ? (__mmask16)~load : load, _mm512_set1_epi32(0x29), _mm512_set1_epi32(0x27)), order), one);'),
    ('const __m512i accessed = _mm512_mask_blend_epi32(load, tb, type);', 'const __m512i accessed = M("rest: a store\'s pointer") ? _mm512_mask_blend_epi32(load, ta, type) : _mm512_mask_blend_epi32(load, tb, type);'),
    ('const __mmask16 sized = (_mm512_cmpge_epu32_mask(accessed, _mm512_set1_epi32(IR_I8)) & _mm512_cmple_epu32_mask(accessed, _mm512_set1_epi32(IR_I64))) | _mm512_cmpeq_epi32_mask(accessed, _mm512_set1_epi32(IR_PTR));',
     'const __mmask16 sized = M("rest: atomic of any type") ? FULL : ((M("rest: atomic bit") ? FULL : _mm512_cmpge_epu32_mask(accessed, _mm512_set1_epi32(IR_I8))) & _mm512_cmple_epu32_mask(accessed, _mm512_set1_epi32(M("rest: atomic 128 bits") ? IR_I128 : IR_I64))) | _mm512_cmpeq_epi32_mask(accessed, _mm512_set1_epi32(IR_PTR));'),
    ('const __m512i bytes_log2 = _mm512_sub_epi32(_mm512_set1_epi32(28), _mm512_lzcnt_epi32(ir_type_widths(accessed)));', 'const __m512i bytes_log2 = _mm512_sub_epi32(_mm512_set1_epi32(M("rest: half the alignment") ? 27 : 28), _mm512_lzcnt_epi32(ir_type_widths(accessed)));'),
    ('& _mm512_cmple_epu32_mask(align, _mm512_set1_epi32(31)) &\n                             ((atomic & ordered & sized & _mm512_cmpge_epu32_mask(align, bytes_log2)) | ((__mmask16)~atomic & _mm512_cmpeq_epi32_mask(order, zero)));',
     '& (M("rest: aligned past 2^31") ? FULL : _mm512_cmple_epu32_mask(align, _mm512_set1_epi32(31))) &\n                             ((atomic & ordered & sized & (M("rest: atomic unaligned") ? FULL : _mm512_cmpge_epu32_mask(align, bytes_log2))) | ((__mmask16)~atomic & (M("rest: plain with an order") ? FULL : _mm512_cmpeq_epi32_mask(order, zero))));'),
    # the rules
    ('__mmask16 proved = cbr & (plain | hinted) & _mm512_cmpeq_epi32_mask(ta, _mm512_set1_epi32(IR_I1)) & _mm512_cmplt_epu32_mask(_mm512_max_epu32(b, c), _mm512_set1_epi32((int)f->block_count));',
     '__mmask16 proved = cbr & (M("rest: a branch with any metadata") ? FULL : plain | hinted) & (M("rest: a branch on any type") ? FULL : _mm512_cmpeq_epi32_mask(ta, _mm512_set1_epi32(IR_I1))) & _mm512_cmplt_epu32_mask(M("rest: a branch\'s second block") ? b : M("rest: a branch\'s first block") ? c : _mm512_max_epu32(b, c), _mm512_set1_epi32((int)f->block_count));'),
    ('proved |= save & (plain | hinted);', 'proved |= save & (M("rest: a save with any metadata") ? FULL : plain | hinted);'),
    ('proved |= memory & access & _mm512_cmpeq_epi32_mask(ta, _mm512_set1_epi32(IR_PTR));', 'proved |= memory & (M("rest: any access") ? FULL : access) & (M("rest: an access through any type") ? FULL : _mm512_cmpeq_epi32_mask(ta, _mm512_set1_epi32(IR_PTR)));'),
    ('proved |= stack & plain & _mm512_cmpeq_epi32_mask(ta, _mm512_set1_epi32(IR_I64));', 'proved |= stack & (M("rest: stack with metadata") ? FULL : plain) & (M("rest: stack of any type") ? FULL : _mm512_cmpeq_epi32_mask(ta, _mm512_set1_epi32(IR_I64)));'),
    ('proved |= fence & plain & _mm512_testn_epi32_mask(a, _mm512_set1_epi32((int)~(BUSTER_IR_FENCE_ORDER | BUSTER_IR_FENCE_SIGNAL))) &\n              _mm512_cmple_epu32_mask(_mm512_and_si512(a, _mm512_set1_epi32(BUSTER_IR_FENCE_ORDER)), _mm512_set1_epi32(BUSTER_IR_FENCE_SEQ_CST));',
     'proved |= fence & (M("rest: fence with metadata") ? FULL : plain) & (M("rest: fence with other bits") ? FULL : _mm512_testn_epi32_mask(a, _mm512_set1_epi32((int)~(BUSTER_IR_FENCE_ORDER | BUSTER_IR_FENCE_SIGNAL)))) &\n              (M("rest: fence past seq_cst") ? FULL : _mm512_cmple_epu32_mask(_mm512_and_si512(a, _mm512_set1_epi32(BUSTER_IR_FENCE_ORDER)), _mm512_set1_epi32(BUSTER_IR_FENCE_SEQ_CST)));'),
    ('uint32_t branches = kinds & indirect & plain & (__mmask16)~bad & _mm512_cmpeq_epi32_mask(ta, _mm512_set1_epi32(IR_PTR));',
     'uint32_t branches = kinds & indirect & (M("rest: indirect with metadata") ? FULL : plain) & (__mmask16)~bad & (M("rest: indirect through any type") ? FULL : _mm512_cmpeq_epi32_mask(ta, _mm512_set1_epi32(IR_PTR)));'),
    ('        branches &= branches - 1;\n        proved |= (__mmask16)((uint32_t)ir_indirect_proved(f, start + lane) << lane);',
     '        branches &= branches - 1;\n        proved |= (__mmask16)((uint32_t)(M("rest: indirect lists unread") || ir_indirect_proved(f, start + (M("rest: the first indirect branch\'s list") ? (uint32_t)__builtin_ctz(kinds & indirect) : lane))) << lane);'),
    ('bool failed = (kinds & (__mmask16)~(proved & (__mmask16)~bad)) != 0;', 'bool failed = !M("rest: never fails") && (kinds & (__mmask16)~(proved & (M("rest: columns ignored") ? FULL : (__mmask16)~bad))) != 0;'),
    ('        failed |= ir_check_lanes(f, start, others, checked);\n    }\n    return failed;', '        failed |= !M("rest: the others unchecked") && ir_check_lanes(f, start, others, checked);\n    }\n    return failed;'),
    ('suspect |= ir_check_rest(f, head, second, start, count, rest, checked);', 'suspect |= !M("deferred: the rest ignored") && ir_check_rest(f, head, second, start, count, rest, checked);'),
    # ir_indirect_proved
    ('bool valid = list ? c != 0 && ir_slice(b, c, f->extra_count) : c == BUSTER_IR_NONE;\n    for (uint32_t l = 0; valid && l < count; l += BUSTER_IR_VECTOR_COUNT)',
     'bool valid = list ? (M("indirect: empty list") || c != 0) && (M("indirect: list past the extra") || ir_slice(b, c, f->extra_count)) : M("indirect: a count without a list") || c == BUSTER_IR_NONE;\n    for (uint32_t l = 0; valid && l < (M("indirect: first labels only") && count > 16 ? 16 : count); l += BUSTER_IR_VECTOR_COUNT)'),
    ('inside = lanes & _mm512_cmplt_epu32_mask(label, _mm512_set1_epi32((int)f->label_count));', 'inside = lanes & _mm512_cmplt_epu32_mask(label, _mm512_set1_epi32((int)f->label_count + (M("indirect: one label past") ? 1 : 0)));'),
    ('valid = inside == lanes && _mm512_mask_cmpeq_epi32_mask(lanes, blocks, _mm512_set1_epi32(-1)) == 0;', 'valid = (M("indirect: labels past the function\'s") || inside == lanes) && (M("indirect: labels without blocks") || _mm512_mask_cmpeq_epi32_mask(M("indirect: first label\'s block only") ? (__mmask16)(lanes & 1) : lanes, blocks, _mm512_set1_epi32(-1)) == 0);'),
    ('            blocks = _mm512_maskz_loadu_epi32(lanes, f->labels + l);', '            blocks = _mm512_maskz_loadu_epi32(lanes, f->labels + (M("indirect: all labels from the first") ? 0 : l));'),
    # ir_call_proved: the ABI records
    ('const bool into = abi != NULL && abi->result_size != 0;', 'const bool into = abi != NULL && (M("call: result in memory always") || abi->result_size != 0) && !M("call: result in memory never");'),
    ('const bool result = into ? c < f->instruction_count && f->type[c] == IR_PTR : c == BUSTER_IR_NONE;', 'const bool result = M("call: any c") || (into ? c < f->instruction_count && (M("call: result address of any type") || f->type[c] == IR_PTR) : c == BUSTER_IR_NONE);'),
    ('proved = callee & result & (call->result_type == f->type[i]);', 'proved = callee & (M("call: result unchecked") | result) & (call->result_type == f->type[i]);'),
    ('            if (abi != NULL)\n            {', '            if (abi != NULL && !M("call: records unread") && !(M("call: first records only") && p != 0))\n            {'),
    ('const __m512i sizes = _mm512_mask_i32gather_epi32(_mm512_setzero_si512(), held, offsets, &f->passed[abi->passed + p].size, 1);', 'const __m512i sizes = _mm512_mask_i32gather_epi32(_mm512_setzero_si512(), held, offsets, &f->passed[abi->passed + (M("call: the first records again") ? 0 : p)].size, 1);'),
    ('failed |= held & _mm512_cmpneq_epi32_mask(sizes, _mm512_setzero_si512()) & _mm512_cmpneq_epi32_mask(type, _mm512_set1_epi32(IR_PTR));', 'failed |= held & _mm512_cmpneq_epi32_mask(sizes, _mm512_setzero_si512()) & _mm512_cmpneq_epi32_mask(type, _mm512_set1_epi32(IR_PTR)) & (M("call: the first argument\'s record only") ? (__mmask16)1 : FULL);'),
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
    new = re.sub(r'\bNONE\b', NONE, re.sub(r'\bFULL\b', FULL, new))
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
