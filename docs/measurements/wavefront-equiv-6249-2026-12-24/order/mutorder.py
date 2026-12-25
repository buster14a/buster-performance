# mutorder.py [NAMES]: plants one mistake at a time in the rule for order and in the timing of reads; the self-test must notice each
import os, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/784911910304/scratchpad"; T=S+"/order/tools/wavefront"; D="/dev/shm/mo"
O,R,X="wf_equiv_order.c","wf_equiv_run.c","wf_equiv_term.c"
M=[
("place-logic",O,"!logic && !eq_is_change(t, at)","!eq_is_change(t, at)"),
("place-change",O,"!logic && !eq_is_change(t, at)","!logic"),
("place-any",O,"eq_is_operand(t, read) && (","("),
("place-other",O,"&& (eq_is_operand(t, other) || eq_is_change(t, other)))",")"),
("full-expression",O,"start != BUSTER_EQ_NOWHERE && start == eq_full_expression(t, other)","start != BUSTER_EQ_NOWHERE"),
("comma-any-bracket",O,"open = a != BUSTER_EQ_NOWHERE && eq_has_arguments(t, a) && alone;","open = a != BUSTER_EQ_NOWHERE && alone;"),
("comma-braces",O,"open = a != BUSTER_EQ_NOWHERE && eq_has_arguments(t, a) && alone;","open = a != BUSTER_EQ_NOWHERE && (eq_has_arguments(t, a) || (t->marks[a].kind == '{' && !eq_is_block(t, a)));"),
("value-of-assignment",O,"else if (!low_in && !step && !read_first && !call)","else if (false)"),
("value-with-step",O,"else if (!low_in && !step && !read_first && !call)","else if (!low_in && !read_first && !call)"),
("chooses",O,"open = ops.sets && alone;","open = alone;"),
("first-assignment",O,"b.sets = b.sets || (first && sets);","b.sets = b.sets || sets;"),
("logic",O,"open = !ops.logic && alone;","open = alone;"),
("element",O,"open = !later && eq_stands_alone(","open = eq_stands_alone("),
("builtin",O," && strncmp(c, \"__\", 2u) != 0",""),
("result-any",O,"open = eq_is_result(t, from, to) && ","open = "),
("cast",O,"operand = operand || !eq_may_be_cast(t, mark);","operand = true;"),
("cast-words",O,'strchr(" \\n\\t*", c) != NULL;','strchr(" \\n\\t", c) != NULL;'),
("cast-before-step",O,"(c == ')' && !eq_may_be_cast(t, t->marks[eq_mark_before(t, before + 1u)].other))","c == ')'"),
("alone",O,"const bool alone = eq_stands_alone(t, start, eq_bracket_around(t, read), read);","const bool alone = true;"),
("alone-taken",O,"alone = alone && (taken || (to == BUSTER_EQ_NOWHERE && !top));","alone = alone && true;"),
("alone-statement",O,"(taken || (to == BUSTER_EQ_NOWHERE && !top));","(taken || to == BUSTER_EQ_NOWHERE);"),
("alone-comma",O,"(taken || (to == BUSTER_EQ_NOWHERE && !top));","(taken || !top);"),
("alone-beside",O," || !eq_has_assignment(t, t->marks[in].at, i);"," || true;"),
("alone-beside-any",O," || !eq_has_assignment(t, t->marks[in].at, i);",";"),
("alone-return",O,"taken = list || returns ||","taken = list ||"),
("alone-control",O,"(top && eq_is_control(t, m)) ||",""),
("alone-list",O,"taken = list || returns","taken = returns"),
("alone-operand",O,"from = c == ',' && in == m && i < place ? i + 1u : from;",""),
("alone-end",O,"to = c == ',' && in == m && i > place && to == BUSTER_EQ_NOWHERE ? i : to;",""),
("result-sets",O,"return !ops.sets && !ops.chooses","return !ops.chooses"),
("result-chooses",O,"!ops.sets && !ops.chooses && (","!ops.sets && ("),
("result-call",O,"const bool call = eq_is_word_byte(t->bytes[start]) && pair","const bool call = pair"),
("argument-start",O,"*from = c == ',' && i < at ? next : *from;",""),
("argument-end",O,"*to = c == ',' && i > at ? i : *to;",""),
("bracket-word",O,"else if (read_first && high_in && word)","else if (read_first && high_in && !low_in)"),
("keyword-operand",O,"operand = !eq_is_word_in(t, i + length - 1u,","operand = true || !eq_is_word_in(t, i + length - 1u,"),
("operator-length",O,"return shift && c[2] == '=' ? 3u : twice || member || equals ? 2u : 1u;","return member ? 2u : 1u;"),
("skip-operator",O,"from += low_in || word ? 0u : eq_operator_length(c);","from += low_in || word ? 0u : 1u;"),
("assigns-equal",O,"return length == 1u ? c[0] == '=' :","return length <= 2u && c[0] == '=' ? true :"),
("assigns-less",O,'strchr("<>=!", c[0]) == NULL','strchr("=!", c[0]) == NULL'),
("call-keywords",O,"(eq_is_word_byte(c) && !eq_is_word_in(t, before, others))","eq_is_word_byte(c)"),
("call-cast",O,"has = first == '*' ||","has = true ||"),
("block-never",O,"    bool block = t->marks[m].kind == '{';\n","    bool block = false;\n"),
("block-compound",O,"block = closed != BUSTER_EQ_NOWHERE ?","block = true ? true : closed != BUSTER_EQ_NOWHERE ?"),
("control-never",O,"return t->marks[mark].kind == '(' && before != BUSTER_EQ_NOWHERE && eq_is_word_in(t, before,","return false && t->marks[mark].kind == '(' && before != BUSTER_EQ_NOWHERE && eq_is_word_in(t, before,"),
("semicolon",O,"found = m->kind == ';' ||","found = false ||"),
("block-end",O,"(m->kind == '}' && eq_is_block(t, m->other)) ||",""),
("control-end",O," || (m->kind == ')' && eq_is_control(t, m->other))",""),
("quotes",O,"else if (c == '\"' || c == '\\'')\n        {\n            next =","else if (false)\n        {\n            next ="),
("binary-only-operand",O,"b.binary = b.binary || (operand && !sets","b.binary = b.binary || (!sets"),
("turn-anew",R,"s->full = at <= s->at ? BUSTER_EQ_NOWHERE : s->full;",""),
("own-value-shared",R,"eq_word(&run->q, 8u * bytes, EQ_W_READ, s->acts, 0u, 0u)","eq_word(&run->q, 8u * bytes, EQ_W_READ, 1u, 0u, 0u)"),
("one-read-held",R,"(!held && eq_may_swap(run, read, a, false))","eq_may_swap(run, read, a, false)"),
("one-read-swap",R,"(!held && eq_may_swap(run, read, a, false))","!held"),
("done-calls",R,"    bool done = index < now->from;\n","    bool done = false;\n"),
("own-write",R,"fine = !counts || theirs == w->bytes || (theirs != 0u && w->bytes >= 4u && eq_has_bit_fields(run));","fine = true;"),
("copy-never",R,"? eq_is_copy(run, there) :","? false :"),
("copy-any",R,"? eq_is_copy(run, there) :","? true :"),
("swap-moment",R,"there->moment == read->moment && read->place","read->place"),
("swap-later",R,"there->kind != 'w', !later));","there->kind != 'w', later));"),
("swap-call",R,"read->place, there->place, there->kind != 'w', !later","read->place, there->place, true, !later"),
("done-first",R,"last = last != 0u ? last : v; //","last = v != 0u ? v : last; //"),
("done-fewer",R,"v != 0u && theirs >= ours && (v == last","v != 0u && (v == last"),
("whole-before",R,"(side == 0u ? i != 0u : i + 1u < run->line_count)","(side == 0u && i != 0u)"),
("whole-after",R,"(side == 0u ? i != 0u : i + 1u < run->line_count)","(side == 1u && i + 1u < run->line_count)"),
("come-swap",R,"(eq_may_swap(run, read, other, i > index) && eq_is_whole(q, run, now, read, i, &sure));","eq_is_whole(q, run, now, read, i, &sure);"),
("beside-outermost",R,"while (a->caller != read->caller && a->caller != 0u)","while (a->caller != 0u)"),
("bit-field-write",R," || (theirs != 0u && w->bytes >= 4u && eq_has_bit_fields(run));",";"),
("parts-distance",R,"return a->place == b->place && a->moment == b->moment && eq_distance(q, a->addr, b->addr, &away);","return a->place == b->place && a->moment == b->moment;"),
("parts-never",R,"return a->place == b->place && a->moment == b->moment && eq_distance(q, a->addr, b->addr, &away);","return false && eq_distance(q, a->addr, b->addr, &away);"),
("past-never",R,"    return past;\n","    return false && past;\n"),
("past-now",R," && b->version != s->version;",";"),
("come-later",R,"i < (index > now->to ? index : now->to) && fine","i < index && fine"),
("come-earlier",R,"uint32_t i = now->from < index ? now->from : index; i <","uint32_t i = index; i <"),
("reads-order",R,"            fine = !wrong || eq_is_unordered(","            fine = true || eq_is_unordered("),
("reads-own",R,"eq_has_own_value(run, other) ? i > index && eq_is_past(run, s, other) :","eq_has_own_value(run, other) ? false :"),
("reads-after",R,"i > index ? called > other->time :","i > index ? false :"),
("reads-before",R,": next < other->time;",": false;"),
("own-time",R,"return run->acts[a->time].own;","return a->own;"),
("group",R,"run->acts[run->line[i]].time != a->time || eq_may_come_here","run->line[i] != act || eq_may_come_here"),
("parts-together",R,"!(taken == act || eq_are_parts(&run->q, &run->acts[taken], a)) || run->acts[i].version == s->version;","true;"),
("read-again",R,"            bool fresh = true; // our path hasn't read it\n            for (uint32_t k = s->acts;","            bool fresh = true; // our path hasn't read it\n            for (uint32_t k = 0u;"),
("again",R,"a->value == found ? a->taken : 0u;","a->value == found ? 0u : 0u;"),
("in-order",R,"taken = !run->in_order && alike != 0u ? alike :","taken = alike != 0u ? alike :"),
("may-be-read",R,"(eq_has_own_value(run, a) && eq_may_be_read(run, s, act, &stops))","eq_has_own_value(run, a)"),
("born",X,"t->a == EQ_W_READ ? 255u : 0u;","0u;"),
("place-column",O,None,None),
("bool-never",R,"source->bools[i] = compares && ","source->bools[i] = false && "),
("bool-any",R,"const bool known = e->loads && !e->other && ","const bool known = "),
("trap-never",R,"return s->side == 0u && in != NULL && in->op == EQ_X_UD1;","return false;"),
("trap-always",R,"return s->side == 0u && in != NULL && in->op == EQ_X_UD1;","return s->side == 0u;"),
("cut-calls",R,"        s->end = EQ_IS_CUT;\n        run->too_long = true;\n    }\n    else if (s->side == 0u)\n","        eq_undecided(s, \"many calls\");\n    }\n    else if (s->side == 0u)\n"),
("too-long",R,"fewer || run->too_long || missing != 0u ?","fewer || missing != 0u ?"),
("missing-none",R,"fewer || run->too_long || missing != 0u ?","fewer || run->too_long ?"),
("missing-cut",R,"uint32_t i = cut ? a->called : a->span; i != 0u && !spans","uint32_t i = a->span; i != 0u && !spans"),
("missing-after",R,"(seen[i] & (EQ_SEEN_CUT | EQ_SEEN_AFTER)) != 0u","(seen[i] & EQ_SEEN_CUT) != 0u"),
("more-turns",R,"    run->fixed = run->fixed || (!on && s->side == 0u && s->decided >= run->turns);\n",""),
("last-first",R,"run->last_first ? run->line_count - 1u - i : i","i"),
("settle-never",R,"(alike != 0u && alike == alike_constant)","false"),
("settle-any",R,"(alike != 0u && alike == alike_constant)","alike_constant != 0u"),
("store-partly",X,"while (from < end && ((kept >> (8u * from)) & 0xFFu) == 0xFFu)","while (from < end && ((kept >> (8u * from)) & 0xFFu) != 0u)"),
("store-part-kept",X,"eq_const(q, kept >> (8u * from), 8u * size));","eq_const(q, kept, 8u * size));"),
("store-ones",X,"eq_const(q, (ones & ~kept) >> (8u * from), 8u * size));","eq_const(q, 0u, 8u * size));"),
("whole-never",R,"eq_is_whole(q, run, now, read, i, &sure))","true)"),
("done-by-count",R,"(v == last || eq_known(now->path, eq_test(q, EQ_IS_EQUAL, v, last)) == 1u)","true"),
("done-unsure",R,"        *sure = found;\n",""),
("cut-not-compared",R,"if (a->end != EQ_IS_UNDEFINED && !looks && !(cut && a->version == 0u))","if (a->end != EQ_IS_UNDEFINED && !looks && !cut)"),
]
def one(m):
    name,f,a,b=m
    d=f"{D}/{name}"; shutil.rmtree(d,ignore_errors=True); os.makedirs(d)
    for x in os.listdir(T):
        if x.startswith("wf_equiv"): shutil.copy(f"{T}/{x}",d)
    q=open(f"{d}/wf_equiv_test.c").read(); import re
    q,n=re.subn(r"#define BUSTER_EQ_TEST_BATCHES \d+u","#define BUSTER_EQ_TEST_BATCHES 2u",q); assert n==1; open(f"{d}/wf_equiv_test.c","w").write(q)
    s=open(f"{d}/{f}").read()
    if a is None: return name,"skipped",""
    if s.count(a)!=1: return name,f"the text is there {s.count(a)} times",""
    open(f"{d}/{f}","w").write(s.replace(a,b))
    r=subprocess.run(["clang","-std=c17","-O1","-march=x86-64-v3","-fno-strict-aliasing","-w","-I",T,"-I",S+"/order/tools/wavefront",f"{d}/wf_equiv.c","-lm","-o",f"{d}/eq"],capture_output=True,text=True)
    if r.returncode: return name,"doesn't compile",r.stderr[:300]
    try: r=subprocess.run([f"{d}/eq","--self-test","--jobs","1"],capture_output=True,text=True,timeout=400,cwd=S)
    except subprocess.TimeoutExpired: shutil.rmtree(d,ignore_errors=True); return name,"noticed","doesn't end"
    shutil.rmtree(d,ignore_errors=True)
    bad=[l for l in r.stdout.splitlines() if l.startswith("wf_equiv: ")]
    if any("don't compile" in l or "clang: " in l for l in bad): return name,"BROKEN","the pairs don't compile"
    last=(r.stdout.splitlines() or ["crash"])[-1]
    return name,"noticed" if "PASS" not in last else "NOT NOTICED"," | ".join(b[10:110] for b in bad[:3]) or last
want=sys.argv[1:]
with ThreadPoolExecutor(4) as p:
    n=0; missed=0
    for name,v,why in p.map(one,[m for m in M if m[2] is not None and (not want or m[0] in want)]):
        n+=1; missed+=v!="noticed"; print(f"{name:22} {v}  {why}",flush=True)
print(n,"mistakes,",missed,"not noticed")
