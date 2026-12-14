#!/usr/bin/env python3
# mutants.py TREE: not for merge. Plants switchable faults in the verifier's deferred rows' pass (#3449): fault n is
# active where BUSTER_MUTANT=n. Each site is a text that occurs once and its replacement, in which M("name") is the test
# that the fault of that name is active. Prints the numbered list.
import re
import sys

tree = sys.argv[1]
path = tree + '/src/buster/compiler/ir.c'
s = open(path).read()
FULL = '(__mmask16)0xffff'
NONE = '(__mmask16)0'

S = [
    # ir_gather_bytes
    ('return _mm512_maskz_srli_epi32(lanes, bytes, 24);', 'return _mm512_maskz_srli_epi32(lanes, bytes, M("gather: the byte before") ? 16 : 24);'),
    ('''    if (upper != 0)
    {
        bytes = _mm512_mask_i32gather_epi32(bytes, upper''', '''    if (upper != 0 && !M("gather: upper half dropped"))
    {
        bytes = _mm512_mask_i32gather_epi32(bytes, upper'''),
    # ir_check_lanes
    ('failed = ir_check_instruction(f, first + lane, ((checked >> lane) & 1) != 0).error != IR_OK;', 'failed = !M("lanes: never fail") && ir_check_instruction(f, first + lane, M("lanes: all columns proved") || ((checked >> lane) & 1) != 0).error != IR_OK;'),
    ('    while (!failed && lanes != 0)\n    {\n        const uint32_t lane = (uint32_t)__builtin_ctz(lanes);\n        lanes &= lanes - 1;\n        failed =',
     '    while (!failed && lanes != 0)\n    {\n        const uint32_t lane = (uint32_t)__builtin_ctz(lanes);\n        lanes &= M("lanes: first lane only") ? 0 : lanes - 1;\n        failed ='),
    # ir_check_rows_exact
    ('if (check.error == IR_OK && last != (ir_terminator_table[f->op[i]] != 0))', 'if (check.error == IR_OK && !M("exact: no terminator rule") && last != (ir_terminator_table[f->op[i]] != 0))'),
    ('        block += last;\n    }\n    return check;', '        block += M("exact: block never advances") ? 0 : last;\n    }\n    return check;'),
    # ir_call_proved
    ('    if (b < f->call_count)\n    {\n        const IrCall* call = &f->calls[b];', '    if (b < f->call_count + (uint32_t)(M("call: one past the calls") && b == f->call_count && b != 0 ? 1 : 0))\n    {\n        const IrCall* call = &f->calls[M("call: one past the calls") && b == f->call_count ? b - 1 : b];'),
    ('const bool callee = indirect ? !placed & pointer : placed ? a == 0 : (a != 0) & (a < f->symbol_count);',
     'const bool callee = indirect ? (M("call: indirect placed") | !placed) & (M("call: callee not a pointer") | pointer) : placed ? M("call: placed with a symbol") | (a == 0) : (M("call: symbol 0") | (a != 0)) & (M("call: symbol out of range") | (a < f->symbol_count));'),
    ('proved = callee & (call->abi == 0) & (call->result_type == f->type[i]) & (f->c[i] == BUSTER_IR_NONE);',
     'proved = (M("call: any callee") | callee) & (M("call: ABI records ignored") | (call->abi == 0)) & (M("call: result type") | (call->result_type == f->type[i])) & (M("call: c without a result in memory") | (f->c[i] == BUSTER_IR_NONE));'),
    ('for (uint32_t p = 0; p < count; p += BUSTER_IR_VECTOR_COUNT)\n        {\n            const uint32_t remaining = count - p;\n            const __mmask16 held',
     'for (uint32_t p = 0; p < count && !(M("call: first arguments only") && p != 0); p += BUSTER_IR_VECTOR_COUNT)\n        {\n            const uint32_t remaining = count - p;\n            const __mmask16 held'),
    ('const __mmask16 defined = held & _mm512_cmplt_epu32_mask(value, _mm512_set1_epi32((int)f->instruction_count));',
     'const __mmask16 defined = held & (M("call: argument out of range") ? FULL : _mm512_cmplt_epu32_mask(value, _mm512_set1_epi32((int)f->instruction_count)));'),
    ('const __mmask16 typed = _mm512_cmpneq_epi32_mask(type, _mm512_set1_epi32(IR_VOID)) & _mm512_cmplt_epu32_mask(type, _mm512_set1_epi32(IR_TYPE_COUNT));',
     'const __mmask16 typed = (M("call: argument without a type") ? FULL : _mm512_cmpneq_epi32_mask(type, _mm512_set1_epi32(IR_VOID))) & (M("call: argument type too large") ? FULL : _mm512_cmplt_epu32_mask(type, _mm512_set1_epi32(IR_TYPE_COUNT)));'),
    ('const uint32_t parameters = call->parameter_count > p ? call->parameter_count - p : 0;',
     'const uint32_t parameters = call->parameter_count > p + (uint32_t)M("call: one fixed parameter fewer") ? call->parameter_count - p - (uint32_t)M("call: one fixed parameter fewer") : 0;'),
    ('_mm_maskz_loadu_epi8(fixed, fixed_types + call->type_first + p)', '_mm_maskz_loadu_epi8(fixed, fixed_types + call->type_first + (M("call: fixed types of the first 16") ? 0 : p))'),
    ('failed |= held & (__mmask16)~(typed & ((__mmask16)~fixed | _mm512_cmpeq_epi32_mask(type, expected)));',
     'failed |= held & (__mmask16)~(typed & (M("call: fixed argument of another type") ? FULL : (__mmask16)~fixed | _mm512_cmpeq_epi32_mask(type, expected)));'),
    ('proved &= failed == 0;', 'proved &= M("call: arguments ignored") || failed == 0;'),
    ('const __m512i type = ir_operand_types(f, types_low, types_high, head, second, base, value, defined);',
     'const __m512i type = ir_operand_types(f, types_low, types_high, head, second, base - (M("call: window one row early") && base != 0 ? 1u : 0u), value, defined);'),
    # ir_check_deferred
    ('const uint32_t start = first + batch * BUSTER_IR_VECTOR_COUNT;', 'const uint32_t start = first + (M("deferred: batches in a row") ? w : batch) * BUSTER_IR_VECTOR_COUNT;'),
    ('const __mmask16 eligible = (__mmask16)(pending & checked);', 'const __mmask16 eligible = (__mmask16)(pending & (M("deferred: columns not proved") ? 0xffffu : checked));'),
    ('__mmask16 proved = lifetime & _mm512_cmplt_epu32_mask(a, _mm512_set1_epi32((int)f->slot_count)) & _mm512_cmple_epu32_mask(b, _mm512_set1_epi32(1));',
     '__mmask16 proved = lifetime & (M("lifetime: any slot") ? FULL : _mm512_cmplt_epu32_mask(a, _mm512_set1_epi32((int)f->slot_count))) & (M("lifetime: any b") ? FULL : _mm512_cmple_epu32_mask(b, _mm512_set1_epi32(1)));'),
    ('const __mmask16 listed = parameter & _mm512_cmplt_epu32_mask(a, _mm512_set1_epi32((int)f->parameter_count));',
     'const __mmask16 listed = parameter & (M("parameter: any index") ? FULL : _mm512_cmplt_epu32_mask(a, _mm512_set1_epi32((int)f->parameter_count)));'),
    ('const __mmask16 later = listed & _mm512_cmpge_epu32_mask(a, _mm512_set1_epi32(64));', 'const __mmask16 later = listed & _mm512_cmpge_epu32_mask(a, _mm512_set1_epi32(M("parameter: groups of 128") ? 128 : 64));'),
    ('proved |= listed & _mm512_cmpeq_epi32_mask(parameter_type, type);', 'proved |= listed & (M("parameter: any type") ? FULL : _mm512_cmpeq_epi32_mask(parameter_type, type));'),
    ('proved |= widen & source_float & _mm512_cmplt_epu32_mask(source_bits, result_bits);',
     'proved |= widen & (M("fext: any source") ? FULL : source_float) & (M("fext: same width") ? _mm512_cmple_epu32_mask(source_bits, result_bits) : _mm512_cmplt_epu32_mask(source_bits, result_bits));'),
    ('proved |= narrow & source_float & _mm512_cmpgt_epu32_mask(source_bits, result_bits);',
     'proved |= narrow & (M("ftrunc: any source") ? FULL : source_float) & (M("ftrunc: same width") ? _mm512_cmpge_epu32_mask(source_bits, result_bits) : _mm512_cmpgt_epu32_mask(source_bits, result_bits));'),
    ('proved |= bits & _mm512_cmpeq_epi32_mask(source_bits, result_bits) &', 'proved |= bits & (M("bitcast: any widths") ? FULL : _mm512_cmpeq_epi32_mask(source_bits, result_bits)) &'),
    ('((__mmask16)~(source_mask | result_mask) | _mm512_cmpeq_epi32_mask(source, type) | (source_mask & result_integer) | (source_integer & result_mask));',
     '(M("bitcast: any kinds") ? FULL : (__mmask16)~(source_mask | result_mask) | _mm512_cmpeq_epi32_mask(source, type) | (source_mask & (M("bitcast: mask to anything") ? FULL : result_integer)) | ((M("bitcast: anything to mask") ? FULL : source_integer) & result_mask));'),
    ('const __m512i source = ir_operand_types(f, types_low, types_high, head, second, base, a, casts);', 'const __m512i source = ir_operand_types(f, M("casts: window of the first rows") ? head : types_low, M("casts: window of the first rows") ? second : types_high, head, second, base, a, casts);'),
    ('suspect |= (decided & (__mmask16)~proved) != 0;', 'suspect |= !M("deferred: never suspect") && (decided & (__mmask16)~proved) != 0;'),
    ('call_count += (uint32_t)__builtin_popcount(called);', 'call_count += M("deferred: calls dropped") ? 0 : (uint32_t)__builtin_popcount(called);'),
    ('_mm512_maskz_compress_epi32(called, _mm512_add_epi32(_mm512_set1_epi32((int)start), lane_index))', '_mm512_maskz_compress_epi32(called, _mm512_add_epi32(_mm512_set1_epi32((int)(M("deferred: calls of the chunk\'s first batch") ? first : start)), lane_index))'),
    ('        if (rest != 0)\n        {\n            suspect |= ir_check_lanes(f, start, rest, checked);', '        if (rest != 0 && !M("deferred: other rows skipped"))\n        {\n            suspect |= ir_check_lanes(f, start, rest, checked);'),
    ('const uint32_t rest = pending & (uint32_t)(__mmask16)~(decided | called);', 'const uint32_t rest = pending & (uint32_t)(__mmask16)~(decided | called | (M("deferred: unproved columns skipped") ? (__mmask16)~checked : NONE));'),
    ('    for (uint32_t k = 0; k < call_count; k += 1)\n    {\n        if (!ir_call_proved(f, head, second, calls[k]))\n        {\n            suspect |= ir_check_instruction(f, calls[k], true).error != IR_OK;',
     '    for (uint32_t k = 0; k < call_count && !(M("deferred: first call only") && k != 0); k += 1)\n    {\n        if (!ir_call_proved(f, head, second, calls[k]))\n        {\n            suspect |= !M("deferred: unproved calls accepted") && ir_check_instruction(f, calls[k], true).error != IR_OK;'),
    # ir_check_rows: the entry's parameters
    ('const __mmask16 parameter = active & _mm_cmpeq_epi8_mask(_mm_maskz_loadu_epi8(active, f->op), _mm_set1_epi8(IR_PARAM)) & _mm512_cmplt_epu32_mask(a, _mm512_set1_epi32((int)listed));',
     'const __mmask16 parameter = active & (M("entry: any opcode") ? FULL : _mm_cmpeq_epi8_mask(_mm_maskz_loadu_epi8(active, f->op), _mm_set1_epi8(IR_PARAM))) & (M("entry: any index") ? FULL : _mm512_cmplt_epu32_mask(a, _mm512_set1_epi32((int)(M("entry: the function\'s parameters, not 64") ? f->parameter_count : listed))));'),
    ('entry_parameters = parameter & _mm_cmpeq_epi8_mask(expected, _mm512_castsi512_si128(head));', 'entry_parameters = parameter & (M("entry: any type") ? FULL : _mm_cmpeq_epi8_mask(expected, _mm512_castsi512_si128(head)));'),
    ('const uint32_t first_left = first_pending & ~(entry_parameters & checked_masks[0]);', 'const uint32_t first_left = first_pending & ~(entry_parameters & (M("entry: columns not proved") ? 0xffffu : (uint32_t)checked_masks[0]));'),
    ('const uint32_t emptied = (uint32_t)((first_pending != 0) & (first_left == 0));', 'const uint32_t emptied = (uint32_t)((first_pending != 0) & (M("entry: first batch always dropped") | (first_left == 0)));'),
    ('        entry_parameters = 0;\n        waiting_count -= emptied;', '        entry_parameters = M("entry: every chunk\'s") ? entry_parameters : 0;\n        waiting_count -= emptied;'),
    ('pending_masks, checked_masks, waiting + emptied, waiting_count);', 'pending_masks, checked_masks, (M("entry: list not advanced") ? waiting : waiting + emptied), waiting_count);'),
    # ir_check_rows
    ('waiting_count += pending != 0;', 'waiting_count += M("rows: first waiting batch only") ? (uint32_t)(pending != 0 && waiting_count == 0) : pending != 0;'),
    ('bool suspect = bad_terms != 0;', 'bool suspect = !M("rows: terminators ignored") && bad_terms != 0;'),
    ('bad_terms |= (uint32_t)(actual ^ expected);', 'bad_terms |= M("rows: missing terminators ignored") ? (uint32_t)(actual & (__mmask16)~expected) : (uint32_t)(actual ^ expected);'),
    ('suspect |= ir_check_deferred(', 'suspect |= !M("rows: deferred verdict ignored") && ir_check_deferred('),
    ('check = ir_check_rows_exact(f, chunk_first, first, chunk_block);',
     'check = ir_check_rows_exact(f, chunk_first, first, M("rows: exact from the next chunk\'s block") ? block : chunk_block);'),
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
    assert s.count(old) == 1, (s.count(old), old)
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
