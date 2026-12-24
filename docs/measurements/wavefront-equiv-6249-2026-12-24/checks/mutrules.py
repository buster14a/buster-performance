import subprocess,os,sys,shutil
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/784911910304/scratchpad"; src="/home/user/buster/tools/wavefront/"
M=[ # name, old, new
('compare width taken before narrowing', '    const uint32_t width = eq_at(q, a)->width;\n    const bool unknown = !eq_is_const(q, a) && !eq_is_const(q, b);', '    const uint32_t width = 32u;\n    const bool unknown = !eq_is_const(q, a) && !eq_is_const(q, b);'),
('equal values learned as a fact of the path', 'eq_learn(q, c.equal ? unequal : path, no);', 'eq_learn(q, path, no);'),
('sign extension of the wrong bit', 'n.op == EQ_SEXT && lo >= inner ? inner - 1u : lo;', 'n.op == EQ_SEXT && lo >= inner ? inner - 2u : lo;'),
('a load skips a store one byte away', 'apart = place >= size || place + bytes <= 0;', 'apart = place + 1 >= size || place + bytes <= 0;'),
('two halves joined the wrong way', '            value = other > 0 ? eq_cat(q, st.b, value) : eq_cat(q, value, st.b);', '            value = other > 0 ? eq_cat(q, value, st.b) : eq_cat(q, st.b, value);'),
('a store moves over one that may alias', '        const bool apart = known ? away >= bytes || away + size <= 0 : eq_apart(q, st.a, addr);\n        if (covers)', '        const bool apart = known ? away >= bytes || away + size <= 0 : true;\n        if (covers)'),
('a load ignores stores that may alias', 'away + (int64_t)bytes <= 0 : q->loose || eq_apart(q, addr, st.a);', 'away + (int64_t)bytes <= 0 : true;'),
('less than in the other order', 'return turn ? eq_not(eq_or(q, eq_test_as_is(q, what, b, a, false), eq_test_as_is(q, EQ_IS_EQUAL, a, b, false)))', 'return turn ? eq_not(eq_test_as_is(q, what, b, a, false))'),
('a cancelled constant with the wrong sign', '            right.constant = constant > 0 ? 0u : 0u - (uint64_t)constant;', '            right.constant = constant > 0 ? 0u : (uint64_t)constant;'),
('overlap question one byte short', 'eq_const(q, (uint64_t)(size + bytes - 1), 64u)), false, why);', 'eq_const(q, (uint64_t)(size + bytes - 2), 64u)), false, why);'),
('a reason without one answer', '            r->of[i] = x->of[i] | y->of[i];', '            r->of[i] = x->of[i];'),
('equal functions with one operand unchecked', 'same = f.imm == g.imm && eq_equal_in(q, c, f.a, g.a, why) &&', 'same = f.imm == g.imm &&'),
('a byte from the wrong end of a store', 'result = eq_ext(q, st.b, 8u * (uint32_t)place, n->width);', 'result = eq_ext(q, st.b, eq_at(q, st.b)->width - n->width - 8u * (uint32_t)place, n->width);'),
("a product's operand unchecked", 'same = eq_equal_in(q, c, x.b, y.b, why) && eq_equal_in(q, c, x.c, y.c, why);\n        same = same ||', 'same = eq_equal_in(q, c, x.b, y.b, why);\n        same = same ||'),
('and-not simplified wrongly', 'result = constant ? b : op == EQ_XOR && v == mask ? eq_invert(q, a) : a;', 'result = constant ? b : op == EQ_XOR && v == mask ? eq_sub(q, eq_const(q, 0u, width), a) : a;'),
("a sum's low part drops a factor", 'p->times = rest.op == EQ_LIN ? rest.imm : 1u;', 'p->times = 1u;'),
('a denied equality taken as a fact', 'agree = eq_agrees(q, c, eq_not(c->denied[i].bit), BUSTER_EQ_CASE_STEPS, &because);', 'agree = eq_agrees(q, c, c->denied[i].bit, BUSTER_EQ_CASE_STEPS, &because);'),
('odd overlap with the older bytes only', 'result = eq_as_it_is(q, c, eq_func(q, n->width, BUSTER_EQ_OVERLAP + (uint64_t)size, away, st.b, before));', 'result = eq_as_it_is(q, c, before);'),
('the two parts of a load swapped', '                result = eq_cat(q, s->above, result);\n', '                result = eq_cat(q, result, s->above);\n'),
('the lower part of a join from bit 0', '                lo = p->lo;\n', '                lo = 0u;\n'),
("a small constant's logic too narrow", 'const uint32_t low = v <= 0xFFu ? 8u : v <= 0xFFFFu ? 16u : 32u;', 'const uint32_t low = v <= 0xFFFu ? 8u : v <= 0xFFFFu ? 16u : 32u;'),
('a nested zero extension not widened', ': p->op == EQ_ZEXT ? eq_zext(q, result, p->width)', ': p->op == EQ_ZEXT ? eq_term(q, EQ_SEXT, p->width, result, 0u, 0u, 0u, eq_at(q, result)->flags)'),
("a nested sum's rest left out", '                p->rest = rest.op == EQ_LIN ? rest.b : 0u;\n', '                p->rest = 0u;\n'),
("any value goes where clang's has an undefined bit", '        const EqBit no = eq_restrict(q, apart, level, false);\n        apart = eq_and(q, no, eq_restrict(q, apart, level, true));', '        apart = BUSTER_EQ_FALSE;'),
('the frame at one place only', 'eq_is_proof(result) && i < run->every && i < BUSTER_EQ_PAGE', 'false && i < BUSTER_EQ_PAGE'),
("an aligned frame's locals counted from the entry", '(slot->at < 0 && s->slots_from[k] != 0u ? s->slots_from[k] : entry)', 'entry'),
("a local's alignment not compared", '(out->lo & (theirs->align - 1u)) != 0u && theirs->align != 0u', 'false'),
('any loaded byte of a local taken as unset', 'return n->op == EQ_LOAD && n->a == addr && eq_at(&run->q, n->b)->op == EQ_MEM;', 'return n->op == EQ_LOAD;'),
('a division that may trap not reported', '    else if (s->side == 1u && known != 0u && eq_meet(q, &s->path, traps, BUSTER_EQ_BRANCH_STEPS, NULL) != BUSTER_EQ_FALSE && eq_stands(run, s, traps))', '    else if (false)'),
("the stack's alignment at calls not asked", "else if (s->side == 1u && (eq_at(q, rsp)->imm & 15u) != 0u && eq_stands(run, s, BUSTER_EQ_TRUE))", "else if (false)"),
("a callee's aligned argument not asked for", "e->sig->align != 0u && (eq_at(q, rsp)->imm & (e->sig->align - 1u)) != 0u", "false"),
('stores to every local left out', '        result = s->locals[i].number != number;', '        result = true;'),
('wrong half of a restricted diagram', 'n.level == level ? part[value ? 1 : 0]', 'n.level == level ? part[value ? 0 : 1]'),
]
def run(i):
    n,a,b=M[i]; d=f"{S}/t/mut/{i}"; shutil.rmtree(d,ignore_errors=True); os.makedirs(d)
    for f in os.listdir(src):
        if f.startswith("wf_equiv") and f.endswith(".c"): shutil.copy(src+f,d)
    at=[d+"/"+f for f in os.listdir(d) if f.endswith(".c") and "_test" not in f and a in open(d+"/"+f).read()]
    if len(at)!=1 or open(at[0]).read().count(a)!=1: return n,"NOT PLANTED"
    p=at[0]; s=open(p).read()
    open(p,"w").write(s.replace(a,b))
    r=subprocess.run(["clang","-std=c17","-O2","-march=x86-64-v3","-fno-strict-aliasing","-Wno-unused-function","-w","-I"+src,d+"/wf_equiv.c","-lm","-o",d+"/t"],capture_output=True,text=True)
    if r.returncode: return n,"BUILD "+r.stderr[:200]
    import signal
    pr=subprocess.Popen([d+"/t","--self-test","--jobs","1"],stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True,start_new_session=True)
    try: out,err=pr.communicate(timeout=90)
    except subprocess.TimeoutExpired:
        os.killpg(pr.pid,signal.SIGKILL); pr.communicate(); return n,"timeout"
    r=subprocess.CompletedProcess([],pr.returncode,out,err)
    first=[l for l in r.stdout.splitlines() if l.startswith("wf_equiv:")]
    return n,("caught: "+first[0][:110]) if r.returncode else "MISSED"
sel=[int(x) for x in sys.argv[1:]] or range(len(M))
with ThreadPoolExecutor(4) as ex:
    for n,r in ex.map(run,sel): print(f"{n:48s} {r}",flush=True)
