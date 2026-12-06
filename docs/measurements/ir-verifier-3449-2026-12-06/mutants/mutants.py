#!/usr/bin/env python3
# mutants.py TREE: not for merge. Plants switchable faults in the verifier's new vector code (#3449): fault n is active
# where BUSTER_MUTANT=n. Each site is a text that occurs once and its replacement, in which M("name") is the test that
# the fault of that name is active. Prints the numbered list.
import re
import sys

tree = sys.argv[1]
path = tree + '/src/buster/compiler/ir.c'
s = open(path).read()
FULL = '(__mmask16)0xffff'
NONE = '(__mmask16)0'

S = [
    # ir_check_batch_rest
    ('''_mm512_cmpeq_epi32_mask(flags, one) &
                             _mm512_cmpeq_epi32_mask(align, zero);''',
     '''(M("hint: any flags") ? FULL : _mm512_cmpeq_epi32_mask(flags, one)) &
                             (M("hint: any alignment") ? FULL : _mm512_cmpeq_epi32_mask(align, zero));'''),
    ('const __mmask16 hinted = (_mm512_cmpeq_epi32_mask(op, _mm512_set1_epi32(IR_CBR)) | _mm512_cmpeq_epi32_mask(op, _mm512_set1_epi32(IR_STACK_SAVE)))',
     'const __mmask16 hinted = (M("hint: any opcode") ? FULL : _mm512_cmpeq_epi32_mask(op, _mm512_set1_epi32(IR_CBR)) | _mm512_cmpeq_epi32_mask(op, _mm512_set1_epi32(IR_STACK_SAVE)))'),
    ('memory & _mm512_testn_epi32_mask(flags, _mm512_set1_epi32(~BUSTER_IR_ACCESS_FLAGS)) & _mm512_cmple_epu32_mask(align, _mm512_set1_epi32(31));',
     'memory & (M("access: other flags") ? FULL : _mm512_testn_epi32_mask(flags, _mm512_set1_epi32(~BUSTER_IR_ACCESS_FLAGS))) & (M("access: any alignment") ? FULL : _mm512_cmple_epu32_mask(align, _mm512_set1_epi32(31)));'),
    ('_mm512_mask_blend_epi32(load, _mm512_set1_epi32(0x29), _mm512_set1_epi32(0x27))',
     '_mm512_mask_blend_epi32(M("access: orders swapped") ? (__mmask16)~load : load, _mm512_set1_epi32(0x29), _mm512_set1_epi32(0x27))'),
    ('access & ((atomic & allowed_order) | ((__mmask16)~atomic & _mm512_cmpeq_epi32_mask(order, zero)));',
     'access & ((atomic & (M("access: atomic of any order") ? FULL : allowed_order)) | ((__mmask16)~atomic & (M("access: plain with an order") ? FULL : _mm512_cmpeq_epi32_mask(order, zero))));'),
    ('_mm512_cmple_epu32_mask(accessed, _mm512_set1_epi32(IR_I64))) | _mm512_cmpeq_epi32_mask(accessed, _mm512_set1_epi32(IR_PTR));',
     '_mm512_cmple_epu32_mask(accessed, _mm512_set1_epi32(M("atomic: 128 bits") ? IR_I128 : IR_I64))) | (M("atomic: no pointer") ? NONE : _mm512_cmpeq_epi32_mask(accessed, _mm512_set1_epi32(IR_PTR)));'),
    ('_mm512_sub_epi32(_mm512_set1_epi32(28), _mm512_lzcnt_epi32(ir_type_widths(accessed)));',
     '_mm512_sub_epi32(_mm512_set1_epi32(M("atomic: half the alignment") ? 27 : 28), _mm512_lzcnt_epi32(ir_type_widths(accessed)));'),
    ('(sized & _mm512_cmpge_epu32_mask(align, bytes_log2));',
     '((M("atomic: any type") ? FULL : sized) & (M("atomic: any alignment") ? FULL : _mm512_cmpge_epu32_mask(align, bytes_log2)));'),
    ('bad |= metadata & (__mmask16)~(hinted | fine);',
     'bad |= M("metadata: all accepted") ? NONE : metadata & (__mmask16)~(hinted | fine);'),
    ('_mm512_cmplt_epu32_mask(a, _mm512_set1_epi32((int)f->slot_count)) & _mm512_cmple_epu32_mask(b, one);',
     '(M("lifetime: any slot") ? FULL : _mm512_cmplt_epu32_mask(a, _mm512_set1_epi32((int)f->slot_count))) & (M("lifetime: any b") ? FULL : _mm512_cmple_epu32_mask(b, one));'),
    ('_mm512_set1_epi32(IR_RULE_FTRUNC)) & _mm512_cmpgt_epu32_mask(ta, type)) |', '_mm512_set1_epi32(IR_RULE_FTRUNC)) & (M("ftrunc: same width") ? _mm512_cmpge_epu32_mask(ta, type) : _mm512_cmpgt_epu32_mask(ta, type))) |'),
    ('_mm512_set1_epi32(IR_RULE_FEXTEND)) & _mm512_cmplt_epu32_mask(ta, type)));', '_mm512_set1_epi32(IR_RULE_FEXTEND)) & (M("fextend: same width") ? _mm512_cmple_epu32_mask(ta, type) : _mm512_cmplt_epu32_mask(ta, type))));'),
    ('done |= open & a_float & ', 'done |= open & (M("float casts: any operand") ? FULL : a_float) & '),
    ('_mm512_cmpeq_epi32_mask(rules, _mm512_set1_epi32(IR_RULE_STACK)) & _mm512_cmpeq_epi32_mask(ta, _mm512_set1_epi32(IR_I64));',
     '_mm512_cmpeq_epi32_mask(rules, _mm512_set1_epi32(IR_RULE_STACK)) & (M("stack: any type") ? FULL : _mm512_cmpeq_epi32_mask(ta, _mm512_set1_epi32(IR_I64)));'),
    ('& _mm512_testn_epi32_mask(a, _mm512_set1_epi32((int)~(BUSTER_IR_FENCE_ORDER | BUSTER_IR_FENCE_SIGNAL))) &',
     '& (M("fence: other bits") ? FULL : _mm512_testn_epi32_mask(a, _mm512_set1_epi32((int)~(BUSTER_IR_FENCE_ORDER | BUSTER_IR_FENCE_SIGNAL)))) &'),
    ('_mm512_cmple_epu32_mask(_mm512_and_si512(a, _mm512_set1_epi32(BUSTER_IR_FENCE_ORDER)), _mm512_set1_epi32(BUSTER_IR_FENCE_SEQ_CST));',
     '(M("fence: any order") ? FULL : _mm512_cmple_epu32_mask(_mm512_and_si512(a, _mm512_set1_epi32(BUSTER_IR_FENCE_ORDER)), _mm512_set1_epi32(BUSTER_IR_FENCE_SEQ_CST)));'),
    ('parameters & _mm512_cmplt_epu32_mask(local, _mm512_set1_epi32(64));', 'parameters & _mm512_cmplt_epu32_mask(local, _mm512_set1_epi32(M("parameter: groups of 128") ? 128 : 64));'),
    ('done |= grouped & _mm512_cmpeq_epi32_mask(expected, type);', 'done |= grouped & (M("parameter: any type") ? FULL : _mm512_cmpeq_epi32_mask(expected, type));'),
    ('| _mm512_cmpeq_epi32_mask(ta, type) | (a_mask & result_integer) | (a_integer & result_mask);',
     '| _mm512_cmpeq_epi32_mask(ta, type) | (a_mask & (M("bitcast: mask to anything") ? FULL : result_integer)) | ((M("bitcast: anything to mask") ? FULL : a_integer) & result_mask);'),
    ('done |= bitcast & kinds & _mm512_cmpeq_epi32_mask(ir_type_widths(ta), ir_type_widths(type));',
     'done |= bitcast & (M("bitcast: any kinds") ? FULL : kinds) & (M("bitcast: any widths") ? FULL : _mm512_cmpeq_epi32_mask(ir_type_widths(ta), ir_type_widths(type)));'),
    ('_mm512_cmpeq_epi32_mask(rules, _mm512_set1_epi32(IR_RULE_INDIRECT)) & _mm512_cmpeq_epi32_mask(ta, _mm512_set1_epi32(IR_PTR));',
     '_mm512_cmpeq_epi32_mask(rules, _mm512_set1_epi32(IR_RULE_INDIRECT)) & (M("indirect: any operand type") ? FULL : _mm512_cmpeq_epi32_mask(ta, _mm512_set1_epi32(IR_PTR)));'),
    # ir_indirect_proved
    ('bool valid = list ? c != 0 && ir_slice(b, c, f->extra_count) : c == BUSTER_IR_NONE;',
     'bool valid = list ? (M("indirect: empty list") || c != 0) && ir_slice(b, c, f->extra_count) : M("indirect: c without a list") || c == BUSTER_IR_NONE;'),
    ('for (uint32_t l = 0; valid && l < count; l += BUSTER_IR_VECTOR_COUNT)', 'for (uint32_t l = 0; valid && l < count && !(M("indirect: first labels only") && l != 0); l += BUSTER_IR_VECTOR_COUNT)'),
    ('valid = inside == lanes && _mm512_mask_cmpeq_epi32_mask(lanes, blocks, _mm512_set1_epi32(-1)) == 0;',
     'valid = (M("indirect: label out of range") || inside == lanes) && (M("indirect: label without a block") || _mm512_mask_cmpeq_epi32_mask(lanes, blocks, _mm512_set1_epi32(-1)) == 0);'),
    # ir_call_proved
    ('(placed ? a == 0 : a != 0 && a < f->symbol_count) : pointer && !placed) && call.result_type == f->type[i] &&',
     '(placed ? M("call: placed with a symbol") || a == 0 : (M("call: symbol 0") || a != 0) && (M("call: symbol out of range") || a < f->symbol_count)) : (M("call: callee not a pointer") || pointer) && (M("call: indirect placed") || !placed)) && (M("call: result type") || call.result_type == f->type[i]) &&'),
    ('''(into ? c < f->instruction_count && f->type[c] == IR_PTR : c == BUSTER_IR_NONE);
        for (uint32_t p = 0; valid && p < call.argument_count; p += BUSTER_IR_VECTOR_COUNT)''',
     '''(into ? c < f->instruction_count && (M("call: result address not a pointer") || f->type[c] == IR_PTR) : M("call: c without a result in memory") || c == BUSTER_IR_NONE);
        for (uint32_t p = 0; valid && p < call.argument_count && !(M("call: first arguments only") && p != 0); p += BUSTER_IR_VECTOR_COUNT)'''),
    ('const uint32_t fixed = call.parameter_count > p ? call.parameter_count - p : 0;',
     'const uint32_t fixed = call.parameter_count > p + (uint32_t)M("call: one fixed parameter fewer") ? call.parameter_count - p - (uint32_t)M("call: one fixed parameter fewer") : 0;'),
    ('_mm_maskz_loadu_epi8(typed, f->call_types + call.type_first + p)', '_mm_maskz_loadu_epi8(typed, f->call_types + call.type_first + (M("call: fixed types of the first chunk") ? 0 : p))'),
    ('''__mmask16 good = inside & _mm512_cmpneq_epi32_mask(types, _mm512_setzero_si512()) & _mm512_cmplt_epu32_mask(types, _mm512_set1_epi32(IR_TYPE_COUNT)) &
                             ((__mmask16)~typed | _mm512_cmpeq_epi32_mask(types, expected));''',
     '''__mmask16 good = (M("call: argument out of range") ? lanes : inside) & (M("call: argument without a type") ? FULL : _mm512_cmpneq_epi32_mask(types, _mm512_setzero_si512())) & (M("call: argument type too large") ? FULL : _mm512_cmplt_epu32_mask(types, _mm512_set1_epi32(IR_TYPE_COUNT))) &
                             (M("call: fixed argument of another type") ? FULL : (__mmask16)~typed | _mm512_cmpeq_epi32_mask(types, expected));'''),
    ('&f->passed[abi->passed + p].size, 1);', '&f->passed[abi->passed + (M("call: records of the first chunk") ? 0 : p)].size, 1);'),
    ('good &= _mm512_cmpeq_epi32_mask(sizes, _mm512_setzero_si512()) | _mm512_cmpeq_epi32_mask(types, _mm512_set1_epi32(IR_PTR));',
     'good &= M("call: memory argument not a pointer") ? FULL : _mm512_cmpeq_epi32_mask(sizes, _mm512_setzero_si512()) | _mm512_cmpeq_epi32_mask(types, _mm512_set1_epi32(IR_PTR));'),
    # ir_operand_types, ir_gather32
    ('const __m512i ending = _mm512_sub_epi32(value, _mm512_set1_epi32(3));', 'const __m512i ending = _mm512_sub_epi32(value, _mm512_set1_epi32(M("types: far value one before") ? 4 : 3));'),
    ('_mm512_zextsi128_si512(_mm512_cvtepi32_epi8(value)), second))));', '_mm512_zextsi128_si512(_mm512_cvtepi32_epi8(value)), M("types: second 64 from the first") ? head : second))));'),
    ('''            if (upper != 0)
            {
                bytes = ''', '''            if (upper != 0 && !M("types: upper half dropped"))
            {
                bytes = '''),
    ('''    if (upper != 0)
    {
        result = _mm512_mask_i32gather_epi32(result, upper''', '''    if (upper != 0 && !M("gather32: upper half dropped"))
    {
        result = _mm512_mask_i32gather_epi32(result, upper'''),
    # dominance: the batch
    ('const __mmask16 use_a = active & (_mm512_test_epi32_mask(operands, one) | (_mm512_test_epi32_mask(optional, one) & _mm512_cmpneq_epi32_mask(a, none)));', 'const __mmask16 use_a = active & (M("dominance: listed lanes direct operands") ? (__mmask16)~listed : FULL) & (_mm512_test_epi32_mask(operands, one) | (_mm512_test_epi32_mask(optional, one) & _mm512_cmpneq_epi32_mask(a, none)));'),
    ('const __mmask16 later_a = after_a & _mm512_cmpge_epu32_mask(a, end);', 'const __mmask16 later_a = after_a & (M("dominance: every a after is later") ? FULL : _mm512_cmpge_epu32_mask(a, end));'),
    ('const __mmask16 later_b = after_b & _mm512_cmpge_epu32_mask(b, end);', 'const __mmask16 later_b = after_b & (M("dominance: every b after is later") ? FULL : _mm512_cmpge_epu32_mask(b, end));'),
    ('const __mmask16 later_c = after_c & _mm512_cmpge_epu32_mask(c, end);', 'const __mmask16 later_c = after_c & (M("dominance: every c after is later") ? FULL : _mm512_cmpge_epu32_mask(c, end));'),
    ('ir_use_append(stream, later_a, a, blocks);', 'ir_use_append(stream, M("dominance: later a dropped") ? NONE : later_a, a, blocks);'),
    ('ir_use_append(stream, later_b, b, blocks);', 'ir_use_append(stream, M("dominance: later b dropped") ? NONE : later_b, b, blocks);'),
    ('ir_use_append(stream, later_c, c, blocks);', 'ir_use_append(stream, M("dominance: later c dropped") ? NONE : later_c, c, blocks);'),
    ('''    if (listed != 0)
    {
        pending |= ir_dominance_listed''', '''    if (listed != 0 && !M("dominance: listed skipped"))
    {
        pending |= ir_dominance_listed'''),
    ('const __mmask16 uncommon = _kor_mask16(_kor_mask16(after_a, after_b), _kor_mask16(after_c, listed));',
     'const __mmask16 uncommon = _kor_mask16(_kor_mask16(M("uncommon: a after ignored") ? NONE : after_a, M("uncommon: b after ignored") ? NONE : after_b), _kor_mask16(M("uncommon: c after ignored") ? NONE : after_c, M("uncommon: listed ignored") ? NONE : listed));'),
    # dominance: lists and phis
    ('late |= before & _mm512_cmpge_epu32_mask(value, index);', 'late |= M("list: late unchecked") ? NONE : before & _mm512_cmpge_epu32_mask(value, index);'),
    ('const __mmask16 other = (lanes & (__mmask16)~before) | (lanes & _mm512_cmplt_epu32_mask(value, start));',
     'const __mmask16 other = (M("list: later blocks dropped") ? NONE : lanes & (__mmask16)~before) | (M("list: earlier blocks dropped") ? NONE : lanes & _mm512_cmplt_epu32_mask(value, start));'),
    ('''    for (uint32_t p = 0; p < count; p += BUSTER_IR_VECTOR_COUNT)
    {
        const uint32_t remaining = count - p;
        const __mmask16 lanes = remaining >= BUSTER_IR_VECTOR_COUNT ? (__mmask16)0xffff : (__mmask16)((1u << remaining) - 1u);
        const __m512i value = _mm512_maskz_loadu_epi32(lanes, f->extra + at + p);''',
     '''    for (uint32_t p = 0; p < count && !(M("list: first chunk only") && p != 0); p += BUSTER_IR_VECTOR_COUNT)
    {
        const uint32_t remaining = count - p;
        const __mmask16 lanes = remaining >= BUSTER_IR_VECTOR_COUNT ? (__mmask16)0xffff : (__mmask16)((1u << remaining) - 1u);
        const __m512i value = _mm512_maskz_loadu_epi32(lanes, f->extra + at + p);'''),
    ('''            if (stream != 0)
            {
                ir_dominance_phi(f, stream, i);''', '''            if (stream != 0 && !M("phi: dropped"))
            {
                ir_dominance_phi(f, stream, i);'''),
    ('for (uint32_t p = 0; p < count; p += BUSTER_IR_VECTOR_COUNT / 2)', 'for (uint32_t p = 0; p < count && !(M("phi: first eight only") && p != 0); p += BUSTER_IR_VECTOR_COUNT / 2)'),
    ('_mm512_maskz_compress_epi32(0xaaaa, listed), _mm512_maskz_compress_epi32(0x5555, listed));',
     '_mm512_maskz_compress_epi32(M("phi: value and block swapped") ? 0x5555 : 0xaaaa, listed), _mm512_maskz_compress_epi32(M("phi: value and block swapped") ? 0xaaaa : 0x5555, listed));'),
    ('const uint32_t count = call ? f->calls[f->b[i]].argument_count : ir_extra_value_count(f, i);',
     'const uint32_t count = call ? (M("listed: call arguments skipped") ? 0 : f->calls[f->b[i]].argument_count) : (M("listed: scatter and intrinsic lists skipped") ? 0 : ir_extra_value_count(f, i));'),
    # dominance: the stream
    ('const __mmask16 outside = _mm512_cmpeq_epi32_mask(use_leave, zero) | _mm512_cmpgt_epu32_mask(definition_enter, use_enter) | _mm512_cmplt_epu32_mask(definition_leave, use_leave);',
     'const __mmask16 outside = (M("flush: unreachable use") ? NONE : _mm512_cmpeq_epi32_mask(use_leave, zero)) | (M("flush: entry order") ? NONE : _mm512_cmpgt_epu32_mask(definition_enter, use_enter)) | (M("flush: leave order") ? NONE : _mm512_cmplt_epu32_mask(definition_leave, use_leave));'),
    ('stream->suspect |= (lanes & _mm512_cmpneq_epi32_mask(definition, use) & outside) != 0;',
     'stream->suspect |= !M("flush: never suspect") && (lanes & (M("flush: same block not exempt") ? FULL : _mm512_cmpneq_epi32_mask(definition, use)) & outside) != 0;'),
    ('definition_enter = ir_gather32(stream->dominance->enter, lanes, definition);', 'definition_enter = M("flush: unpacked definition entry") ? zero : ir_gather32(stream->dominance->enter, lanes, definition);'),
    ('definition_leave = ir_gather32(stream->dominance->leave, lanes, definition);', 'definition_leave = M("flush: unpacked definition leave") ? _mm512_set1_epi32(-1) : ir_gather32(stream->dominance->leave, lanes, definition);'),
    ('use_enter = ir_gather32(stream->dominance->enter, lanes, use);', 'use_enter = M("flush: unpacked use entry") ? _mm512_set1_epi32(-1) : ir_gather32(stream->dominance->enter, lanes, use);'),
    ('use_leave = ir_gather32(stream->dominance->leave, lanes, use);', 'use_leave = M("flush: unpacked use leave") ? one_mutant : ir_gather32(stream->dominance->leave, lanes, use);'),
    ('definition_enter = _mm512_srli_epi32(definition_span, 16);', 'definition_enter = M("flush: packed definition entry") ? zero : _mm512_srli_epi32(definition_span, 16);'),
    ('definition_leave = _mm512_and_si512(definition_span, low);', 'definition_leave = M("flush: packed definition leave") ? low : _mm512_and_si512(definition_span, low);'),
    ('use_enter = _mm512_srli_epi32(use_span, 16);', 'use_enter = M("flush: packed use entry") ? low : _mm512_srli_epi32(use_span, 16);'),
    ('use_leave = _mm512_and_si512(use_span, low);', 'use_leave = M("flush: packed use leave") ? one_mutant : _mm512_and_si512(use_span, low);'),
    ('_mm512_mask_storeu_epi32(spans + first, active, _mm512_or_si512(_mm512_slli_epi32(enter, 16), leave));',
     '_mm512_mask_storeu_epi32(spans + first, active, _mm512_or_si512(_mm512_slli_epi32(enter, 16), M("packed: spans with every leave") ? _mm512_set1_epi32(0xffff) : leave));'),
    # dominance: the driver
    ('if (first + count == f->instruction_count && stream.count != 0)', 'if (first + count == f->instruction_count && stream.count != 0 && !M("driver: no final flush"))'),
    ('if (pending != 0 || stream.suspect)', 'if (pending != 0 || (stream.suspect && !M("driver: suspect ignored")))'),
    ('settled = stream.count == 0 ? first + count : settled;', 'settled = stream.count == 0 || M("driver: settled at every batch") ? first + count : settled;'),
    ('ordered = ordered && ir_dominance_batch(f, NULL, NULL, NULL, NULL, first, count) == 0;', 'ordered = ordered && (M("ordered: batch skipped") || ir_dominance_batch(f, NULL, NULL, NULL, NULL, first, count) == 0);'),
    # v8: the loop without a tree
    ('uint32_t pending = ir_dominance_batch(f, cfg, NULL, NULL, NULL, first, remaining < BUSTER_IR_VECTOR_COUNT ? remaining : BUSTER_IR_VECTOR_COUNT);',
     'uint32_t pending = M("order: batch skipped") ? 0 : ir_dominance_batch(f, cfg, NULL, NULL, NULL, first, remaining < BUSTER_IR_VECTOR_COUNT ? remaining : BUSTER_IR_VECTOR_COUNT);'),
    ('return dominance != 0 ? ir_check_tree(f, cfg, dominance, scratch) : ir_check_order(f, cfg);',
     'return dominance != 0 && !M("dominance: tree ignored") ? ir_check_tree(f, cfg, dominance, scratch) : ir_check_order(f, cfg);'),
]

names = []
def number(match):
    name = match.group(1)
    if name not in names:
        names.append(name)
    return '(ir_mutant == %d)' % (names.index(name) + 1)

gone = [old for old, new in S if s.count(old) == 0]
S = [(old, new) for old, new in S if s.count(old) != 0]
print('dropped %d sites' % len(gone), file=sys.stderr)
wrong = [(s.count(old), old) for old, new in S if s.count(old) != 1]
for count, old in wrong:
    print(count, old, file=sys.stderr)
assert not wrong
for old, new in S:
    assert s.count(old) == 1, (s.count(old), old)
    new = re.sub(r'\bNONE\b', NONE, re.sub(r'\bFULL\b', FULL, new)).replace('one_mutant', '_mm512_set1_epi32(1)')
    s = s.replace(old, re.sub(r'M\("([^"]*)"\)', number, new))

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
