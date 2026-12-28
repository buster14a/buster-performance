# mainlines.py DIR FIX...: puts main's current lines into an intermediate tree: `word` (lower.c's masks of names) and `ptr` (a pointer's assignment)
import sys
D=sys.argv[1]+'/src/buster/compiler/'
def rep(f,pairs):
    s=open(D+f).read()
    for a,b in pairs:
        assert s.count(a)==1,(f,s.count(a),a[:90]); s=s.replace(a,b)
    open(D+f,'w').write(s)
if 'word' in sys.argv[2:]:
    rep('lower.c',[('    const uint64_t m_id = (uint64_t)_mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(WF_TOK_IDENT));\n    const uint64_t m_val = ','    const uint64_t m_id = (uint64_t)_mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(WF_TOK_IDENT));\n    const uint64_t m_word = (uint64_t)_mm512_cmpge_epu8_mask(vk, _mm512_set1_epi8(WF_TOK_KW_BASE));\n    const uint64_t m_val = '),
     ('    const uint64_t names = m_id | (uint64_t)mp_l;\n','    const uint64_t names = m_id | m_word | (uint64_t)mp_l;\n'),
     ('    const __m512i v_id = _mm512_set1_epi8(WF_TOK_IDENT);\n    const __m512i v_','    const __m512i v_id = _mm512_set1_epi8(WF_TOK_IDENT);\n    const __m512i v_word = _mm512_set1_epi8(WF_TOK_KW_BASE);\n    const __m512i v_'),
     ('        const uint64_t m_id = (uint64_t)_mm512_cmpeq_epi8_mask(vk, v_id);\n','        const uint64_t m_id = (uint64_t)_mm512_cmpeq_epi8_mask(vk, v_id);\n        const uint64_t m_word = (uint64_t)_mm512_cmpge_epu8_mask(vk, v_word);\n'),
     ('(((m_id | (uint64_t)mp_l) >> 1) | (UINT64_C(1) << 63))','(((m_id | m_word | (uint64_t)mp_l) >> 1) | (UINT64_C(1) << 63))')])
if 'ptr' in sys.argv[2:]:
    rep('lower_walk_expr.c',[('const uint32_t lm = (lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? BUSTER_WF_TY_ARRAY : ~7u;','const uint32_t lm = (lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? eng->ptr_assign_cold : ~7u;')])
