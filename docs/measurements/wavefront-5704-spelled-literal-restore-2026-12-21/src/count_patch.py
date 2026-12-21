# count_patch.py TREE: adds the spelled-literal census (-DBUSTER_WF_SPELL_CENSUS) to a copy of buster's tree. Out of tree.
import sys
t = sys.argv[1]
p = t + '/src/buster/compiler/c_wavefront_pp.c'; s = open(p).read()
a = "BUSTER_WF_COLD\nstatic int64_t wf_pp_spell_lit_value_cold(WfEngine* eng, uint32_t off)\n{\n"
assert s.count(a) == 1
census = r'''#ifdef BUSTER_WF_SPELL_CENSUS
enum { WF_SC_CALLS, WF_SC_TOKENS, WF_SC_OOB, WF_SC_SAME_LINE, WF_SC_NEAR_4K, WF_SC_BLOCKS, WF_SC_BLOCKS_HIT, WF_SC_G16_HIT, WF_SC_CHAR3,
       WF_SC_CHAR4, WF_SC_CHAR_OTHER, WF_SC_CHAR_PREFIX, WF_SC_OCT2, WF_SC_INT_OTHER, WF_SC_HEX_NEG, WF_SC_HEX0, WF_SC_N = WF_SC_HEX0 + 24 };
static uint64_t wf_sc[WF_SC_N];
static uint32_t wf_sc_prev;
__attribute__((noinline)) static void wf_sc_note(WfEngine* eng, uint32_t off)
{
    const uint8_t* const src = eng->src;
    wf_sc[WF_SC_TOKENS] += 1u;
    wf_sc[WF_SC_SAME_LINE] += (off >> 6) == (wf_sc_prev >> 6);
    wf_sc[WF_SC_NEAR_4K] += (off > wf_sc_prev ? off - wf_sc_prev : wf_sc_prev - off) < 4096u;
    wf_sc_prev = off;
    if (off >= eng->src_arena_cap) { wf_sc[WF_SC_OOB] += 1u; }
    else if (src[off] == '\'') { wf_sc[src[off + 1u] != '\\' && src[off + 2u] == '\'' ? WF_SC_CHAR3 : (src[off + 1u] == '\\' && src[off + 3u] == '\'' ? WF_SC_CHAR4 : WF_SC_CHAR_OTHER)] += 1u; }
    else
    {
        uint32_t n = 0u;
        while (wf_ident_char_lut[src[off + n]] != 0u) { n += 1u; }
        if (n >= 1u && src[off + n] == '\'') { wf_sc[WF_SC_CHAR_PREFIX] += 1u; }
        else if (n >= 3u && src[off] == '0' && (src[off + 1u] | 0x20u) == 'x')
        {
            wf_sc[WF_SC_HEX0 + (n < 23u ? n : 23u)] += 1u;
            wf_sc[WF_SC_HEX_NEG] += n == 10u && wf_hex_lut[src[off + 2u]] >= 9u;
        }
        else if (n == 2u) { wf_sc[WF_SC_OCT2] += 1u; }
        else { wf_sc[WF_SC_INT_OTHER] += 1u; }
    }
}
#endif
'''
s = s.replace(a, census + a + "#ifdef BUSTER_WF_SPELL_CENSUS\n    wf_sc[WF_SC_CALLS] += 1u;\n#endif\n")
b = "        uint64_t m = (uint64_t)_mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const void*)(kinds + i)), vspell) & valid;\n        while (m != 0u)\n        {\n            const uint32_t b = (uint32_t)_tzcnt_u64(m);\n            m &= m - 1u;\n            const uint32_t off = datas[i + b];\n"
assert s.count(b) == 1
s = s.replace(b, b.replace("        while (m != 0u)", "#ifdef BUSTER_WF_SPELL_CENSUS\n        wf_sc[WF_SC_BLOCKS] += 1u; wf_sc[WF_SC_BLOCKS_HIT] += m != 0u;\n        wf_sc[WF_SC_G16_HIT] += ((m & 0xffffu) != 0u) + (((m >> 16) & 0xffffu) != 0u) + (((m >> 32) & 0xffffu) != 0u) + ((m >> 48) != 0u);\n#endif\n        while (m != 0u)") + "#ifdef BUSTER_WF_SPELL_CENSUS\n            wf_sc_note(eng, off);\n#endif\n")
open(p, 'w').write(s)
p = t + '/tools/wavefront/wf_cc.c'; s = open(p).read()
k = s.rindex("                    _exit(0);")
dump = r'''#ifdef BUSTER_WF_SPELL_CENSUS
                    {
                        static const char* const nm[] = { "calls", "tokens_restored", "offset_past_arena", "same_line_as_previous", "within_4k_of_previous", "blocks", "blocks_hit", "groups16_hit", "char3", "char4_escape", "char_other", "char_prefixed", "oct2", "int_other", "hex10_bit31" };
                        for (uint32_t i = 0u; i < WF_SC_HEX0; i += 1u) { fprintf(stderr, "SC %s %lu\n", nm[i], (unsigned long)wf_sc[i]); }
                        for (uint32_t i = 0u; i < 24u; i += 1u) { if (wf_sc[WF_SC_HEX0 + i] != 0u) { fprintf(stderr, "SC hex_len_%u %lu\n", i, (unsigned long)wf_sc[WF_SC_HEX0 + i]); } }
                    }
#endif
'''
s = s[:k] + dump + s[k:]
open(p, 'w').write(s)
