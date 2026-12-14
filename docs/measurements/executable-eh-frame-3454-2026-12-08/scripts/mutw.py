import sys
# mutw.py N FILE: plants fault N in the hybrid's reader.
n=int(sys.argv[1]); p=sys.argv[2]; s=open(p).read()
faults=[
 # 0: the walk doesn't zero the marks
 ("        _mm512_mask_storeu_epi8(marks + i, _bzhi_u64(~0ull, left), _mm512_setzero_si512());", "        (void)left;"),
 # 1: the walk marks the fixup after the FDE's
 ("                marks[fixup] = 1;", "                marks[fixup + 1] = 1;"),
 # 2: a full group of 64 marks is zeroed half
 ("        const uint32_t left = fixups_end - i < 64 ? fixups_end - i : 64;", "        const uint32_t left = fixups_end - i < 64 ? fixups_end - i : 32;"),
 # 3: the third four only from ten FDEs
 ("    if (n > 8)\n", "    if (n > 9)\n"),
 # 4: a register's fourth lane from the third's index
 ("    return _mm_insert_epi32(four, (int32_t)column[index[3]], 3);", "    return _mm_insert_epi32(four, (int32_t)column[index[2]], 3);"),
 # 5: the wide addends' lanes not compressed
 ("wide = (__mmask16)_pext_u32(_mm512_test_epi32_mask(kinds, _mm512_set1_epi32(BUSTER_LINK_FIXUP_WIDE)), accepted);", "wide = (__mmask16)(_mm512_test_epi32_mask(kinds, _mm512_set1_epi32(BUSTER_LINK_FIXUP_WIDE)) & accepted);"),
 # 6: the targets not compressed
 ("            targets = _mm512_maskz_compress_epi32(accepted, targets);\n", ""),
 # 7: the entries stop a group early
 ("    for (uint32_t i = 0; fits && written < count; i += 16)\n    {\n        const uint32_t n = fixup_count - i < 16", "    for (uint32_t i = 0; fits && written + 16 < count; i += 16)\n    {\n        const uint32_t n = fixup_count - i < 16"),
 # 8: the second half's wide addends not gathered
 ("addends_high = _mm512_mask_i32gather_epi64(addends_high, (__mmask8)(wide >> 8),", "addends_high = _mm512_mask_i32gather_epi64(addends_high, (__mmask8)0,"),
 # 9: the second four only from six FDEs
 ("    if (n > 4)\n", "    if (n > 5)\n"),
 # 10: the fourth four only from fourteen FDEs
 ("    if (n > 12)\n", "    if (n > 13)\n"),
 # 11: the entries read the marks a fixup late
 ("const __m128i marked = _mm_maskz_loadu_epi8(lanes, marks + i);", "const __m128i marked = _mm_maskz_loadu_epi8(lanes, marks + i + 1);"),
]
old,new=faults[n]
assert s.count(old)==1, (n, s.count(old))
open(p,'w').write(s.replace(old,new))
