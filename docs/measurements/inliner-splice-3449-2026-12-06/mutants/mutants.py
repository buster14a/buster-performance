#!/usr/bin/env python3
# mutants.py TREE N: applies mutant N of the splice to TREE's ir_optimize_inline.c (N out of range: exit 2).
import sys
M = [
 ("far gather dropped", "        if (wide)\n        {\n            const __mmask16 far", "        if (false)\n        {\n            const __mmask16 far"),
 ("far gather from 17 on", "_mm512_cmpge_epu32_mask(operand, _mm512_set1_epi32(16))", "_mm512_cmpge_epu32_mask(operand, _mm512_set1_epi32(17))"),
 ("far gather one entry on", "ir_gather32(splice->inner_values, far, operand)", "ir_gather32(splice->inner_values + 1, far, operand)"),
 ("early values below 16 only", "const __mmask16 early = value & _mm512_cmplt_epu32_mask(operand, splice->map_end);", "const __mmask16 early = value & _mm512_cmplt_epu32_mask(operand, _mm512_min_epu32(splice->map_end, _mm512_set1_epi32(16)));"),
 ("early values to one past the last parameter", ".map_end = _mm512_set1_epi32((int32_t)mapped),", ".map_end = _mm512_set1_epi32((int32_t)mapped + 1),"),
 ("early values to the last parameter", ".map_end = _mm512_set1_epi32((int32_t)mapped),", ".map_end = _mm512_set1_epi32((int32_t)mapped - 1),"),
 ("no batch packed", "const __mmask16 keep = _mm_mask_cmpneq_epi8_mask(mask, op, _mm_set1_epi8(IR_PARAM));", "const __mmask16 keep = mask;"),
 ("packed batch stored whole", "stored = (__mmask16)((1u << (uint32_t)__builtin_popcount(keep)) - 1);", "stored = mask;"),
 ("types not packed", "        type = _mm_maskz_compress_epi8(keep, type);\n", ""),
 ("flags not packed", "        flags = _mm_maskz_compress_epi8(keep, flags);\n", ""),
 ("alignments not packed", "        alignment = _mm_maskz_compress_epi8(keep, alignment);\n", ""),
 ("first operands not packed", "        operands[0] = _mm512_maskz_compress_epi32(keep, operands[0]);\n", ""),
 ("third operands not packed", "        operands[2] = _mm512_maskz_compress_epi32(keep, operands[2]);\n", ""),
 ("block among the parameters: only those since the block before taken out", "        before += ir_inline_parameter_count(callee, counted, offset);\n", "        before = ir_inline_parameter_count(callee, counted, offset);\n"),
 ("block among the parameters: counted from the start each time", "        counted = offset;\n", ""),
 ("block past the parameters by the cursor", "callee->block_offsets + block), _mm512_set1_epi32((int32_t)shift));", "callee->block_offsets + block), _mm512_set1_epi32((int32_t)start));"),
 ("blocks past the parameters: 16 a vector, 15 stored", "const __mmask16 mask = remaining >= 16 ? (__mmask16)0xffff : (__mmask16)((1u << remaining) - 1);\n        const __m512i offsets", "const __mmask16 mask = remaining >= 16 ? (__mmask16)0x7fff : (__mmask16)((1u << remaining) - 1);\n        const __m512i offsets"),
 ("the entry's offset left out", "    rewritten->block_offsets[block_base] = start;\n", ""),
 ("parameter count: second chunk's length", "        const uint32_t remaining = end - at;\n        const __mmask64 active", "        const uint32_t remaining = end - first;\n        const __mmask64 active"),
 ("rebuilt node's place by the shift in a packed batch", "const uint32_t at = packed ? splice->inner_values[inner] : inner + splice->shift;", "const uint32_t at = inner + splice->shift;"),
 ("packed batches stop a batch early", "    while (__builtin_expect(first < mapped, 0))\n", "    while (__builtin_expect(first + 16 < mapped, 0))\n"),
 ("packed batch advances 16", "at += ir_inline_splice_batch(&splice, first, at, true, wide, &rebuilt);", "ir_inline_splice_batch(&splice, first, at, true, wide, &rebuilt);\n        at += 16;"),
 ("head: 16 entries' mask by the low bits", "mapped >= 16 ? (__mmask16)0xffff : (__mmask16)((1u << mapped) - 1), inner_values)", "(__mmask16)((1u << (mapped & 15)) - 1), inner_values)"),
 ("values moved by the cursor", ".run = _mm512_set1_epi32((int32_t)shift),", ".run = _mm512_set1_epi32((int32_t)start),"),
 ("wide callee's later batches without the gather", "            ir_inline_splice_batch(&splice, first, first + shift, false, true, &rebuilt);", "            ir_inline_splice_batch(&splice, first, first + shift, false, false, &rebuilt);"),
 ("the cursor ends with the parameters counted", "    cursor->node = start + count - parameters;\n}\n\n// The general expansion", "    cursor->node = start + count;\n}\n\n// The general expansion"),
 ("last parameter's node, not one past it", "mapped = op == IR_PARAM ? node + 1 : mapped;", "mapped = op == IR_PARAM ? node : mapped;"),
]
n = int(sys.argv[2])
if n >= len(M):
    sys.exit(2)
p = sys.argv[1] + "/src/buster/compiler/ir_optimize_inline.c"
s = open(p).read()
name, old, new = M[n]
if s.count(old) != 1:
    print("mutant %d (%s): %d sites" % (n, name, s.count(old)))
    sys.exit(3)
open(p, "w").write(s.replace(old, new))
print("mutant %d: %s" % (n, name))
