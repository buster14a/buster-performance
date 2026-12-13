# Writes oracle/lex.c: the worktree's c_wavefront_lex.c with wf_try_eval_if_flat wrapped: when it accepts a line, the
# general evaluator must give the same answer (abort otherwise); WF_IFXO_COUNTS logs every line with 1/0 (accepted).
s = open("/home/user/buster-wavefront/src/buster/compiler/c_wavefront_lex.c").read()
decl = "static bool wf_try_eval_if_flat(WfEngine* eng, const uint8_t* s, uint32_t n, bool* out_true);\n"
assert s.count(decl) == 1
defn = "static bool wf_try_eval_if_flat(WfEngine* eng, const uint8_t* s, uint32_t n, bool* out_true)\n{"
assert s.count(defn) == 1
s = s.replace(defn, "static bool wf_try_eval_if_flat_impl(WfEngine* eng, const uint8_t* s, uint32_t n, bool* out_true)\n{")
wrapper = r'''
static bool wf_try_eval_if_flat_impl(WfEngine* eng, const uint8_t* s, uint32_t n, bool* out_true);
static bool wf_try_eval_if_flat(WfEngine* eng, const uint8_t* s, uint32_t n, bool* out_true)
{
    const bool ok = wf_try_eval_if_flat_impl(eng, s, n, out_true);
    if (ok)
    {
        const uint64_t p0 = (uint64_t)(s - eng->src);
        const int64_t c = wf_pp_eval_if_cold(eng, p0, p0 + n);
        if ((c != 0) != *out_true)
        {
            fprintf(stderr, "IFX ORACLE MISMATCH: flat %d general %d: %.*s\n", (int)*out_true, (int)(c != 0), (int)n, (const char*)s);
            abort();
        }
    }
    if (getenv("WF_IFXO_COUNTS") != NULL)
    {
        static FILE* cf;
        if (cf == NULL) cf = fopen(getenv("WF_IFXO_COUNTS"), "a");
        if (cf != NULL) { fprintf(cf, "%d %.*s\n", ok ? 1 : 0, (int)(n < 160u ? n : 160u), (const char*)s); fflush(cf); }
    }
    return ok;
}
'''
s = s.replace(decl, decl + wrapper)
open("/tmp/claude-0/s/239379767453/scratchpad/ifx/oracle/lex.c", "w").write(s)
print("oracle lex.c written")
