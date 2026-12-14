# Extracts wf_warp_inactive_if and its helpers from c_wavefront_lex.c into a byte-only reference (ref_warp.inc):
# the engine pointer becomes the source pointer, census and #if-stack updates go, and #elif uses recorded results.
import re, sys
src = open(sys.argv[1]).read()
def extract(start_pat):
    i = src.index(start_pat)
    j = src.index("{", i)
    depth = 0
    k = j
    while True:
        c = src[k]
        if c == "{": depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0: break
        k += 1
    if src[k + 1] == ";": k += 1
    return src[i:k + 1]
parts = [
    extract("static const uint8_t wf_ident_char_lut[256]"),
    extract("static inline __attribute__((always_inline)) bool wf_is_line_start_hash("),
    extract("static uint64_t wf_warp_directive_line("),
    extract("static uint32_t wf_skip_update_bc_lc_cold("),
    extract("static inline __attribute__((always_inline)) uint32_t wf_skip_update_bc_64("),
    extract("static uint64_t wf_skip_dir_line_end_fast("),
]
w = extract("static uint64_t wf_warp_inactive_if(")
w = w.replace("static uint64_t wf_warp_inactive_if(WfEngine* eng, uint64_t pos, uint64_t len, bool allow_elif_else)",
              "static __attribute__((noinline)) uint64_t ref_warp(const uint8_t* const src, uint64_t pos, uint64_t len, bool allow_elif_else, const HElif* el, uint32_t nel)")
w = w.replace("    const uint8_t* const src = eng->src;\n", "")
w = re.sub(r"\n\s*wf_census_dir\(eng, [A-Z_]+\);", "", w)
w = w.replace("                    if (eng->pp_if_depth < 64u) eng->pp_if_stack[eng->pp_if_depth++] = 1u;\n                    else wf_fail_cold(eng, \"preprocessor #if nesting depth exceeded\");\n", "")
w = w.replace("                        if (eng->pp_if_depth < 64u) eng->pp_if_stack[eng->pp_if_depth++] = 1u;\n                        else wf_fail_cold(eng, \"preprocessor #if nesting depth exceeded\");\n", "")
old_eval = re.search(r"bool ftrue = false;\n\s*const bool cond_ok = wf_try_eval_if_flat\(.*?\);\n", w, flags=re.S)
assert old_eval, "elif eval not found"
w = w[:old_eval.start()] + "const bool cond_ok = harness_elif(el, nel, hpos);\n" + w[old_eval.end():]
w = re.sub(r"#if BUSTER_WF_ENABLE_TRACE.*?#else\n\s*\(void\)start_pos;\n#endif\n", "    (void)start_pos;\n", w, flags=re.S)
assert "eng" not in w.replace("length", ""), [l for l in w.split("\n") if "eng" in l]
out = "\n\n".join(p.replace("BUSTER_WF_COLD", "").replace("BUSTER_WF_WARM_FE", "") for p in parts) + "\n\n" + w + "\n"
out = out.replace("BUSTER_WF_PRESERVE_COLD", "__attribute__((noinline))")
open("ref_warp.inc", "w").write(out)
print("ok", len(out))
