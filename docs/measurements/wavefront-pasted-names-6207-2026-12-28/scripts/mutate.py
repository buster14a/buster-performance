import subprocess,sys,os,shutil
S=os.environ["WORK"]; REPO=os.environ["REPO"]; W=S+"/worktree"; P=W+"/src/buster/compiler/pp.c" # WORK/worktree: a git worktree of REPO
src=open(REPO+"/src/buster/compiler/pp.c").read(); [shutil.copy(REPO+"/src/buster/compiler/"+x,W+"/src/buster/compiler/"+x) for x in ("engine.h","unit.c")]
M=[("a marked paste ends no plan","ok = ((closes >> t) & 1u) == 0u || !(have && wf_pp_paste_ends_plan(eng, ck, cd));","ok = true;"),
("one marked token ends no plan","refused |= (uint32_t)(n == first + 1u && wf_pp_paste_ends_plan(eng, toks.kind[first], toks.data[first]));",""),
("dropped marked paste kept","ok = wf_flat_has_dropped_cold(cur, n, &dropped_pastes);","ok = true;"),
("function name before a paste","(has_rt_paste && i + 2u < n && cur->kind[i + 2u] == WF_TOK_PP_PASTE) ||",""),
("chain inside a chain","ok = ((uint64_t)_mm512_test_epi8_mask(flags, vopens) & pastes & before) == 0u;","ok = true;"),
("groups from left to right","BUSTER_UNLIKELY(opens > 1u) ? wf_pp_paste_groups(eng, &toks, opens, closes) :",""),
("hides nothing","? 0u : _bzhi_u32(hides, nexp) & ~1u;","? 0u : 0u;"),
("edge","filled |= edge;",""),
("may open: only literals","opens = sa->exp_k[pay][sa->exp_s[pay]] == WF_TOK_LPAREN;","opens = false;"),
("param before a paste","(actual_rt_paste && i + 2u < n && cur->kind[i + 2u] == WF_TOK_PP_PASTE)))","false))"),
("variadic binding","if (sm_var && (sm_raw_pmask | sm_nonraw_pmask) != 0u && va_out == NULL &&","if (false && va_out == NULL &&"),
("call hide set","t_hs & cur->hs_mask[ai]","t_hs"),
("behind a call only (","(src_k[next_i] == WF_TOK_LPAREN || src_k[next_i] == WF_TOK_MACRO_IDENT ||\n            (src_is_body && src_k[next_i] == WF_TOK_IDENT && wf_pp_id_is_macro_bit(eng, src_d[next_i])))","(src_k[next_i] == WF_TOK_LPAREN || (false && src_is_body))"),
("keeps no arguments","if (ok && *io_literal < n && cur->kind[*io_literal]","if (false && *io_literal < n && cur->kind[*io_literal]"),
("body's parens never split","eng->pp_has_split_parens |= wf_pp_parens_split(tk + tstart, ntok);",""),
("token's parens never split","eng->pp_has_split_parens |= sk == WF_TOK_LPAREN || sk == WF_TOK_RPAREN;",""),
("parens at run time","wf_pp_toks_divide_args(pk_buf + es, ee - es, eng->pp_has_split_parens)","wf_pp_toks_divide_args(pk_buf + es, ee - es, false)"),
("unclosed parens","return divides || depth != 0u;","return divides;"),
("deferred: never","bool ok = !(in_call && eng->pp","bool ok = !(false && in_call && eng->pp"),
("deferred: composed call",1,"(deferred_any && eng->pp_has_split_parens)"),
("deferred: call",2,"(deferred_any && eng->pp_has_split_parens)"),
("deferred: object with a plan",3,"(deferred_any && eng->pp_has_split_parens)"),
("deferred: object",4,"(deferred_any && eng->pp_has_split_parens)"),
("alias of one token",5,"!wf_pp_flat_go_on_cold("),
("deferred: token"," || (deferred_any && (sk == WF_TOK_LPAREN || sk == WF_TOK_RPAREN))",""),
("compose with a paste argument","!sm_var && !args_paste)","!sm_var)"),
("compose loses marks","run, BUSTER_WF_PP_SPACE | BUSTER_WF_PP_PASTE_OPENS | BUSTER_WF_PP_PASTE_CLOSES, nhs","run, BUSTER_WF_PP_SPACE, nhs"),
("fold over a close","((closed >> (an - 1u)) & 1u) == 0u &&","true &&"),
("object's last name","!(on > on0 && wf_pp_tok_is_active_func(eng, out_k[on - 1u], out_d[on - 1u]) &&\n                               wf_pp_plan_may_open(sa,","!(false && on > on0 &&\n                               wf_pp_plan_may_open(sa,"),
("a plan taken over with hidden names","!(st_has_paste && wf_pp_tmpl_hides_names(eng, st))","true"),
("a name left in an argument","(on > on0 && wf_pp_call_may_go_on(eng, out_k[on - 1u], out_d[on - 1u], src_k, src_d, next_i, end_i, src_is_body))","false"),
("the counter of a plan that ends","eng->pp_counter = next_i != UINT32_MAX ? eng->pp_counter : counter0;","")
]
sel=sys.argv[1:]
ref=None
for k,(n,a,b) in enumerate(M):
    if sel and str(k) not in sel: continue
    if isinstance(a,int):
        k0=a; parts=src.split(b); w=[i for i in range(1,len(parts))]; at=(k0 if b.startswith("(def") else 3); assert len(parts)>at,(n,len(parts)); t=b.join(parts[:at])+("false" if b.startswith("(def") else "false && !wf_pp_flat_go_on_cold(")+b.join(parts[at:]); open(P,"w").write(t)
    else:
        assert src.count(a)>=1,(n,src.count(a)); open(P,"w").write(src.replace(a,b))
    r=[subprocess.Popen([os.path.dirname(os.path.abspath(__file__))+"/mkcc.sh",W,S+"/bin/cc-m","-Wno-error"],stderr=subprocess.DEVNULL),subprocess.Popen([os.path.dirname(os.path.abspath(__file__))+"/mkcxx.sh",W,S+"/bin/cxx-m","-Wno-error"],stderr=subprocess.DEVNULL)]
    if any(x.wait() for x in r): print(k,n,"DOESN'T BUILD"); continue
    V=REPO+"/src/samples/compiler/values/"; t=S+"/t/mu"
    def fix(cc):
        if subprocess.run([cc,"-w","-std=gnu17","-c",V+"pp_tmpl.c","-o",t+".o"],stderr=subprocess.DEVNULL).returncode: return "refused"
        subprocess.run(["clang","-w",V+"pp_tmpl_main.c",t+".o","-o",t],check=True); return subprocess.run([t],capture_output=True,text=True).stdout
    def nest(cc):
        if subprocess.run([cc,"-w","-std=gnu17","-c",V+"macro_nest.c","-o",t+".o"],stderr=subprocess.DEVNULL).returncode: return "refused"
        subprocess.run(["clang","-w",V+"macro_nest_main.c",t+".o","-o",t],check=True); return subprocess.run([t],capture_output=True,text=True).stdout
    ref=ref or fix("clang"); f=fix(S+"/bin/cc-m")!=ref or nest(S+"/bin/cc-m")!=nest("clang")
    g=subprocess.run([S+"/bin/wf_cxx_check","--generate",S+"/bin/cxx-m","clang","1","1000"],capture_output=True,text=True).stdout.strip().split("\n")[-1].split(", ")[-1]
    print(k,n,"| fixture","FAILS" if f else "passes","| generator",g,flush=True)
