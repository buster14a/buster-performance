# mutpair.py [NAMES]: plants one mistake at a time in what `wf_equiv pair` needs; the self-test or the kernels must notice each
import os, shutil, subprocess, sys, re
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/784911910304/scratchpad"; T=S+"/t/pairfix/tools/wavefront"; D="/dev/shm/mp3"
R,X,V,I="wf_equiv_run.c","wf_equiv_term.c","wf_equiv_vector.c","wf_equiv_x86.c"
M=[
# what #6453's first review led to
("versions-settle",R,"const bool can = !versions || eq_is_constant(ours, y->st_shndx);","const bool can = true;"),
("versions-first-constant",R,"((!run->pair && thing->section[0] != 0u) ||","((thing->section[0] != 0u) ||"),
("versions-nameless",R,"else if (!inside || side == 0u || run->pair)","else if (!inside || side == 0u)"),
("widen-half",X,"result = eq_lin(q, eq_zext_part(q, n.a, width), n.imm, result, 1u, 0u);","result = eq_lin(q, eq_zext_part(q, n.a, width), 1u, result, 1u, 0u);"),
("load-next-byte",X,"eq_lin_of(q, n.a, 1u, zero, 0u, i);","eq_lin_of(q, n.a, 1u, zero, 0u, i > 1u ? 1u : i);"),
("bit-place",V,"v = eq_const(q, (uint64_t)bits[i] << i | n.imm, i + 1u);","v = eq_const(q, (uint64_t)bits[i] << (i & 7u) | n.imm, i + 1u);"),
("bit-zero-lost",V,"else if (bits[i] == BUSTER_EQ_FALSE)\n        {\n            v = eq_zext_part(q, v, i + 1u);","else if (bits[i] == BUSTER_EQ_FALSE)\n        {\n            v = eq_term(q, EQ_CAT, i + 1u, zero, v, 0u, 0u, n.flags);"),
("widen-any-sum",X,"n.width != width && eq_is_small_sum(q, t, UINT64_C(1) << n.width);","n.width != width;"),
# which bytes are used
("pages-never",R,"        eq_same_pages_touched(run, b);\n","        (void)eq_same_pages_touched;\n"),
("pages-first-byte",R,"at += writes || bytes == 1u ? 1u : bytes - 1u","at += writes ? 1u : bytes"),
("pages-writes-read",R,"== (pass != 2u) && (!writes || (m.imm & 256u) != 0u);","== (pass != 2u);"),
("pages-their-condition",R,"eq_not(eq_and(q, there, m.c != 0u ? m.c : BUSTER_EQ_TRUE))","eq_not(there)"),
("pages-our-condition",R,"EqBit missing = n.c != 0u ? n.c : BUSTER_EQ_TRUE;\n            // First","EqBit missing = BUSTER_EQ_TRUE;\n            // First"),
("pages-writes-by-page",R,"(uint32_t)m.imm & 255u, !writes && pass != 0u)","(uint32_t)m.imm & 255u, pass != 0u)"),
("page-end",R,"BUSTER_EQ_PAGE - (uint64_t)apart, 64u)","BUSTER_EQ_PAGE - (uint64_t)apart + 1u, 64u)"),
("page-side",R,"eq_ext(q, away < 0 ? x : last, 0u, 12u)","eq_ext(q, x, 0u, 12u)"),
("page-apart",R,"away < 0 ? -away : away - (int64_t)size + 1;","away < 0 ? -away : away - (int64_t)size;"),
("page-apart-below",R,"const int64_t apart = away < 0 ? -away :","const int64_t apart = away < 0 ? -away - 1 :"),
("page-far",R,"result = apart < (int64_t)BUSTER_EQ_PAGE ? eq_test(","result = true ? eq_test("),
("page-any",R,"result = !pages ? eq_test(q, EQ_IS_BELOW, eq_sub(q, x, a), eq_const(q, size, 64u))","result = pages ? BUSTER_EQ_TRUE : !pages ? eq_test(q, EQ_IS_BELOW, eq_sub(q, x, a), eq_const(q, size, 64u))"),
("byte-near",R,"eq_test(q, EQ_IS_BELOW, eq_sub(q, x, a), eq_const(q, size, 64u))","eq_test(q, EQ_IS_BELOW, eq_sub(q, x, a), eq_const(q, 2u * size, 64u))"),
# an address that is one of a few places
("places-read-always",R,"const EqBit before = eq_also_if(run, is[i]);\n        const EqTerm there","const EqBit before = eq_only_if(run, run->when != 0u ? run->when : BUSTER_EQ_TRUE);\n        const EqTerm there"),
("places-write-always",R,"const EqBit before = eq_also_if(run, is[i]);\n        eq_write_there","const EqBit before = eq_only_if(run, run->when != 0u ? run->when : BUSTER_EQ_TRUE);\n        eq_write_there"),
("places-last",R,"result = i == 0u ? there : eq_choose(q, is[i], there, result);","result = there;"),
("places-no-old",R,"eq_write_there(run, s, at[i], eq_choose(&run->q, is[i], value, old));","eq_write_there(run, s, at[i], value);"),
("places-nested",R,"return eq_only_if(run, run->when != 0u ? eq_and(&run->q, run->when, is) : is);","return eq_only_if(run, is);"),
("places-digit",R,"value |= one ? UINT64_C(1) << vary[i] : 0u;","value |= one ? UINT64_C(1) << vary[i > 1u ? 1u : i] : 0u;"),
("places-too-many",R,"return count <= BUSTER_EQ_PLACES ? count : 0u;","return count <= BUSTER_EQ_PLACES ? count : BUSTER_EQ_PLACES;"),
("places-always-bits",R,"always |= bits[i] == BUSTER_EQ_TRUE ? UINT64_C(1) << i : 0u;",""),
# tables
("table-digits",R,"__builtin_clz(((uint32_t)t->size - 1u) | 1u);","__builtin_clz((uint32_t)t->size | 1u);"),
("table-too-large",R,"eq_undecided(s, \"a table of more than 4096 bytes\");","(void)0;"),
("table-limit-less",R,"if (inside && t->size > BUSTER_EQ_TABLE_BYTES)","if (inside && t->size >= BUSTER_EQ_TABLE_BYTES)"),
("table-beyond",R,"const bool inside = table && eq_is_in_object(run, s, addr, bytes);","const bool inside = table;"),
("table-order",R,"left[k] = eq_choose(q, at[i], left[2u * k + 1u], left[2u * k]);\n            }\n        }\n        result = known","left[k] = eq_choose(q, at[i], left[2u * k], left[2u * k + 1u]);\n            }\n        }\n        result = known"),
("table-start",R,"t->section[s->side], t->at[s->side] + i, bytes)","t->section[s->side], t->at[s->side] + i + 1u, bytes)"),
("object-end",R,"at < t->size + BUSTER_EQ_PAGE && at + bytes > t->size)","at < t->size + BUSTER_EQ_PAGE && at > t->size)"),
# loops and functions
("cut-silent",R,"run->cut = run->cut || end == EQ_IS_CUT;",""),
("cut-both",R,"run->full_second = run->full_second || end != EQ_IS_CUT;","run->full_second = true;"),
("cut-long-silent",R,"        s->end = EQ_IS_CUT;\n        run->too_long = true;\n    }\n    else\n    {\n        eq_undecided(s, why);","        s->end = EQ_IS_CUT;\n    }\n    else\n    {\n        eq_undecided(s, why);"),
("cut-missing",R,"const uint32_t missing = side == 1u ? eq_count_missing(run, 1u) : first;","const uint32_t missing = first;"),
("static-not-followed",R,"const bool own = run->pair && f != UINT32_MAX && ob->functions[f].local;","const bool own = false;"),
# registers
("unset-zero",V,"*at = eq_word(eq_of(run), 64u, EQ_W_CLOBBER,","*at = 1u ? eq_const(eq_of(run), 0u, 64u) : eq_word(eq_of(run), 64u, EQ_W_CLOBBER,"),
# the diagrams' order and exact numbers
("exact-cut",X,"return !q->lanes && ((t->op == EQ_LIN && !one)","return ((t->op == EQ_LIN && !one)"),
("small-most",X,"    return most < limit;","    return most <= limit;"),
("small-factor",X,"most += (unsigned __int128)(more ? n.imm : 1u) * eq_most(","most += (unsigned __int128)1u * eq_most("),
("small-signed",X,"eq_is_small_sum(q, t, UINT64_C(1) << (n.width - 1u))","eq_is_small_sum(q, t, UINT64_C(1) << n.width)"),
("widen-factor",X,"result = eq_lin(q, eq_zext_part(q, n.a, width), n.imm, result, 1u, 0u);","result = eq_lin(q, eq_zext_part(q, n.a, width), n.imm & 7u, result, 1u, 0u);"),
("bit-of-level",X,"return q->lanes ? place - first : first - place;","return q->lanes ? (place - first) ^ (place - first == 7u ? 1u : 0u) : first - place;"),
("chooser-none",X,"found = q->chooses[i] == t;","found = false;"),
# lanes
("mask-merge",V,"lanes[i] = eq_choose(q, chooses[i], lanes[i], old[i]);","lanes[i] = eq_choose(q, chooses[i], lanes[i], eq_const(q, 0u, width));"),
("load-always",V,"lanes[i] = eq_const(q, 0u, width);\n        if (chooses[i] != BUSTER_EQ_FALSE)\n        {\n            const EqBit before = eq_only_if(run, chooses[i]);","lanes[i] = eq_const(q, 0u, width);\n        if (chooses[i] != BUSTER_EQ_FALSE)\n        {\n            const EqBit before = eq_only_if(run, BUSTER_EQ_TRUE);"),
("store-always",V,"const EqBit before = eq_only_if(run, chooses[i]);\n            eq_write_memory","const EqBit before = eq_only_if(run, BUSTER_EQ_TRUE);\n            eq_write_memory"),
("store-no-old",V,"eq_write_memory(run, s, at, eq_choose(q, chooses[i], lanes[i], old));","eq_write_memory(run, s, at, lanes[i]);"),
("above-kept",V,"v[k] = i * per + k < count ? lanes[i * per + k] : eq_const(q, 0u, width);","v[k] = i * per + k < count ? lanes[i * per + k] : lanes[count - 1u];"),
("count-carry",V,"for (uint32_t k = 0u; k < 4u; k += 1u)\n            {\n                const EqBit digit","for (uint32_t k = 0u; k < 3u; k += 1u)\n            {\n                const EqBit digit"),
("shift-all",V,"else if (!turns)\n            {\n                all = eq_or(q, all, bits[i]);\n            }",""),
("shift-sar",V,"result = op == EQ_L_SAR ? eq_sext(q, eq_ext(q, x, width - 1u, 1u), width) : eq_const(q, 0u, width);","result = eq_const(q, 0u, width);"),
("rotate-way",V,"const uint32_t low = op == EQ_L_ROL ? width - n : n;","const uint32_t low = op == EQ_L_ROR ? width - n : n;"),
("clamp-low",V,"is_signed ? ~(eq_mask(width) >> 1) : 0u, wide);","is_signed ? ~(eq_mask(width) >> 1) + 1u : 0u, wide);"),
("clamp-high",V,"is_signed ? eq_mask(width) >> 1 : eq_mask(width), wide);","eq_mask(width), wide);"),
("average-round",V,"eq_zext(q, y, twice), 1u, 1u), 1u, width); break;","eq_zext(q, y, twice), 1u, 0u), 1u, width); break;"),
("greater-turned",V,"r = eq_choose_lane(q, EQ_IS_LESS, y, x, ones, zero); break;","r = eq_choose_lane(q, EQ_IS_LESS, x, y, ones, zero); break;"),
("min-signed",V,"case EQ_L_MIN_SIGNED: r = eq_choose_lane(q, EQ_IS_LESS, early, late, early, late); break;","case EQ_L_MIN_SIGNED: r = eq_choose_lane(q, EQ_IS_BELOW, early, late, early, late); break;"),
("subtract-clamp",V,"case EQ_L_SUB_CLAMP: r = eq_choose_lane(q, EQ_IS_BELOW, x, y, zero, eq_sub(q, x, y)); break;","case EQ_L_SUB_CLAMP: r = eq_sub(q, x, y); break;"),
("absolute-none",V,"case EQ_L_ABSOLUTE: r = eq_choose_lane(q, EQ_IS_LESS, x, zero, eq_sub(q, zero, x), x); break;","case EQ_L_ABSOLUTE: r = eq_choose_lane(q, EQ_IS_LESS, x, zero, eq_invert(q, x), x); break;"),
("leading-zero",V,"r = eq_const(q, width, width);\n            for","r = eq_const(q, 0u, width);\n            for"),
("logic-inverted",V,"return table > 7u ? eq_invert(q, r) : r;","return r;"),
("logic-a",V,"low == 15u - high ? eq_logic(q, EQ_XOR, a, x)","low == 15u - high ? eq_logic(q, EQ_XOR, a, y)"),
("pick-order",V,"left[k] = eq_choose(q, bits[i], left[2u * k + 1u], left[2u * k]);","left[k] = eq_choose(q, bits[i], left[2u * k], left[2u * k + 1u]);"),
("pick-digit",V,"left[0] = table[eq_at(q, index)->imm & (count - 1u)];","left[0] = table[eq_at(q, index)->imm & (count / 2u - 1u)];"),
("choice-arm",X,"ite.a == one ? ite.c : eq_not(ite.c)","ite.a == one ? eq_not(ite.c) : ite.c"),
("choice-rest",X,"result = eq_or(q, ite.a == one ? ite.c : eq_not(ite.c), eq_test_as_is(q, EQ_IS_EQUAL, ite.a == one ? ite.b : ite.a, one, false));","result = ite.a == one ? ite.c : eq_not(ite.c);"),
("narrow-sign",R,"return p->is_signed ? eq_sext(q, low, 32u) : eq_zext(q, low, 32u);","return eq_zext(q, low, 32u);"),
("narrow-above",R,"s->r[p->reg] = eq_cat(q, eq_ext(q, s->r[p->reg], 32u, 32u), eq_extended(q, p, s->r[p->reg]));","s->r[p->reg] = eq_zext(q, eq_extended(q, p, s->r[p->reg]), 64u);"),
("narrow-never",R,"const bool extended = run->pair && p->extends;","const bool extended = false;"),
("float-unordered",V,"5u, 6u, 4u, 15u };","13u, 6u, 4u, 15u };"),
("float-greater",V,"const uint32_t others = (answers & 4u) != 0u ? answers ^ 15u : answers;","const uint32_t others = answers;"),
("float-one-lane",V,"const bool counts = !one || i == 0u;","const bool counts = true;"),
("flags-carry",I,"result = f->a != 0u ? eq_is_zero(q, f->a) ^ f->bit[0] : f->bit[0];","result = f->bit[0];"),
("flags-count",I,"result = which == EQ_F_ZERO ? eq_is_zero(q, f->a) : BUSTER_EQ_FALSE;","result = BUSTER_EQ_FALSE;"),
("extreme-turned",V,"case EQ_L_MAX: r = eq_choose_lane(q, EQ_IS_BELOW, early, late, late, early); break;","case EQ_L_MAX: r = eq_choose_lane(q, EQ_IS_BELOW, early, late, early, late); break;"),
("past-end-named",R,"            eq_touch_past_end(run, s, &run->things[thing], place & ((UINT64_C(1) << BUSTER_EQ_THING_SHIFT) - 1u), addr, bytes);\n",""),
("long-product",V,"const EqTerm cross = eq_add(q, eq_mul(q, low[0], high[1]), eq_mul(q, high[0], low[1]));","const EqTerm cross = eq_mul(q, low[0], high[1]);"),
("turns-claimed",R,"const bool fewer = run->cut && run->turns < run->most;","const bool fewer = false;"),
("pext-back",I,"r = plain ? eq_squeeze_bits(q, x, y, together)","r = plain ? eq_squeeze_bits(q, x, y, !together)"),
]
def one(m):
    name,f,a,b=m
    d=f"{D}/{name}"; shutil.rmtree(d,ignore_errors=True); os.makedirs(d)
    for x in os.listdir(T):
        if x.startswith("wf_equiv"): shutil.copy(f"{T}/{x}",d)
    q=open(f"{d}/wf_equiv_test.c").read()
    q,n=re.subn(r"#define BUSTER_EQ_TEST_BATCHES \d+u","#define BUSTER_EQ_TEST_BATCHES 4u",q); assert n==1; open(f"{d}/wf_equiv_test.c","w").write(q)
    s=open(f"{d}/{f}").read()
    if s.count(a)!=1: return name,f"the text is there {s.count(a)} times",""
    open(f"{d}/{f}","w").write(s.replace(a,b))
    r=subprocess.run(["clang","-std=c17","-O1","-march=x86-64-v3","-fno-strict-aliasing","-w","-I",T,"-I",S+"/t/pairfix/tools/wavefront",f"{d}/wf_equiv.c","-lm","-o",f"{d}/eq"],capture_output=True,text=True)
    if r.returncode: return name,"doesn't compile",r.stderr[:300]
    by="self-test"; why=""
    try: r=subprocess.run([f"{d}/eq","--self-test","--jobs","1"]+(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []),capture_output=True,text=True,timeout=600,cwd=S+"/t/pairfix"); out=r.stdout
    except subprocess.TimeoutExpired: shutil.rmtree(d,ignore_errors=True); return name,"noticed","doesn't end"
    bad=[l for l in out.splitlines() if l.startswith("wf_equiv: ")]
    if any("don't compile" in l or "clang: " in l for l in bad): return name,"BROKEN","the pairs don't compile"
    noticed="PASS" not in (out.splitlines() or ["crash"])[-1]
    why=" | ".join(b[10:110] for b in bad[:3]) or (out.splitlines() or ["crash"])[-1]
    if not noticed:
        by="kernels"
        try: r=subprocess.run([f"{d}/eq","pair","--jobs","1","--known",S+"/t/pairfix/tests/wavefront/equiv/kernels.tsv",S+"/t/pairfix/tests/wavefront/equiv/kernels.c"],capture_output=True,text=True,timeout=900,cwd=S+"/t/pairfix"); noticed=r.returncode!=0; why=" | ".join(l[:90] for l in r.stdout.splitlines() if "functions:" not in l and l.strip())[:200]
        except subprocess.TimeoutExpired: noticed=True; why="doesn't end"
    shutil.rmtree(d,ignore_errors=True)
    return name,("noticed" if noticed else "NOT NOTICED"),by+": "+why
want=[a for a in (sys.argv[1:sys.argv.index("--")] if "--" in sys.argv else sys.argv[1:])]
with ThreadPoolExecutor(int(os.environ.get("J","2"))) as p:
    n=0; missed=0
    for name,v,why in p.map(one,[m for m in M if not want or m[0] in want]):
        n+=1; missed+=v!="noticed"; print(f"{name:22} {v:12} {why[:230]}",flush=True)
    print(f"{n} mistakes, {missed} not noticed")
