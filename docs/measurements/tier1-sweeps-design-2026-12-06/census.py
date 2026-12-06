#!/usr/bin/env python3
# Census of typed streams as test-tape-stream --lowered prints them. Throwaway design tool (Tier 1 redesign issues).
import sys, re, collections, statistics

files = sys.argv[1:]
BR = {'BRANCH_FALSE', 'BRANCH_TRUE'}
JMP = {'JUMP', 'JUMP_VALUE'}
TERM = {'RETURN', 'JUMP', 'JUMP_VALUE', 'JUMP_INDIRECT', 'TAIL_CALL'}
BIN = {'ADD','SUB','MUL','DIV','MOD','AND','OR','XOR','SHL','SHR','PTR_ADD','EQ','NE','LT','LE','GT','GE'}
UN = {'NEG','NOT','CONVERT','LOAD'}
LEAF = {'CONST','LOCAL','LOCAL_ADDRESS','GLOBAL','GLOBAL_ADDRESS','STACK_SAVE','FRAME_ADDRESS'}
STORES_L = {'STORE_LOCAL', 'SET_LOCAL'}

class F: pass

def parse(path):
    funcs = []
    f = None
    for line in open(path, errors='replace'):
        if line.endswith('(lowered)\n'):
            f = F(); f.name = line.split(': ')[-1].split(' ')[0]; f.locals = []; f.calls = []; f.entries = []; f.flags = {}; f.counts = {}; f.params = 0
            funcs.append(f); continue
        if f is None: continue
        s = line.strip()
        if s.startswith('locals '):
            p = s.split(); f.params = int(p[3]); continue
        if s.startswith('local '):
            p = s.split()
            fl = int(p[3].split('=')[1], 0)
            size = 0
            for q in p:
                if q.startswith('size='): size = int(q[5:])
            f.locals.append((p[2], fl, size)); continue
        if s.startswith('call '):
            p = s.split()
            d = dict(q.split('=', 1) for q in p if '=' in q)
            m = re.search(r'result kind=(\d+)', s)
            f.calls.append({'target': p[2], 'args': int(d['arguments']), 'variadic': int(d['variadic']), 'result': int(m.group(1)) if m else 0}); continue
        if s.startswith('flags ') or s.startswith('more ') or s.startswith('counts '):
            for q in s.split()[1:]:
                if '=' in q:
                    k, v = q.split('=', 1); f.flags[k] = v
            continue
        m = re.match(r'^\s*(\d+) ([A-Z_0-9]+)\s+([A-Z0-9]+)\s+(.*)$', line)
        if m:
            f.entries.append((m.group(2), m.group(3), m.group(4).strip()))
    return funcs

funcs = []
for p in files: funcs += parse(p)
defined = {f.name for f in funcs}
N = sum(len(f.entries) for f in funcs)
print(f"functions {len(funcs)}  entries {N}")

kinds = collections.Counter(); classes = collections.Counter()
for f in funcs:
    for k, c, v in f.entries: kinds[k] += 1; classes[c] += 1
print("\nentries by kind:")
for k, n in kinds.most_common(): print(f"  {k:15s} {n:8d} {100*n/N:6.2f}%")
print("\nentries by class:")
for k, n in classes.most_common(): print(f"  {k:6s} {n:8d} {100*n/N:6.2f}%")

# sizes
sizes = sorted(len(f.entries) for f in funcs)
def q(a, p): return a[min(len(a)-1, int(p*len(a)))]
print(f"\nfunction size (entries): median {q(sizes,.5)} p90 {q(sizes,.9)} p99 {q(sizes,.99)} max {sizes[-1]}")
for lim in (16, 64, 256, 1024, 4096):
    n = sum(1 for s in sizes if s < lim); e = sum(s for s in sizes if s < lim)
    print(f"  functions below {lim:5d} entries: {n:5d} ({100*n/len(sizes):5.1f}%), their entries {100*e/N:5.1f}%")

# locals
nl = sorted(len(f.locals) for f in funcs)
tot_l = sum(nl); at = sum(1 for f in funcs for (c, fl, sz) in f.locals if fl & 1); obj = sum(1 for f in funcs for (c, fl, sz) in f.locals if sz)
print(f"\nlocals: total {tot_l}, per function median {q(nl,.5)} p90 {q(nl,.9)} p99 {q(nl,.99)} max {nl[-1]}; address-taken {at} ({100*at/tot_l:.1f}%), objects {obj} ({100*obj/tot_l:.1f}%), parameters {sum(f.params for f in funcs)}")

# control flow, loops, stack depths, SSA estimates
tot_blocks = tot_edges = joins = back = headers = 0
irregular_loops = 0; irregular_funcs = 0; funcs_with_loops = 0
depth_leaders = collections.Counter(); jump_value = 0
eager_header_phis = 0; header_phi_locals_live = 0
cond_norm = 0; cond_total = 0
calls_total = calls_indirect = calls_internal = calls_variadic = 0
loop_entries = 0
maxdepth_hist = collections.Counter()
block_sizes = []
store_local = read_local = 0
promotable_reads = promotable_writes = 0
single_def_locals = 0; promotable_locals = 0
bad_depth = 0
rare = collections.Counter()
scalar_only = 0; scalar_entries = 0
SCALAR_CLASSES = {'VOID','I8','U8','I16','U16','I32','U32','I64','U64','F32','F64'}
SCALAR_KINDS = set(LEAF) | BIN | UN | {'DUP','STORE','SET','STORE_LOCAL','SET_LOCAL','STORE_GLOBAL','SET_GLOBAL','CALL','DISCARD','BRANCH_FALSE','BRANCH_TRUE','JUMP','JUMP_VALUE','RETURN','COPY'}
SCALAR_KINDS -= {'STACK_SAVE','FRAME_ADDRESS'}
for f in funcs:
    E = f.entries; n = len(E)
    is_scalar = all(k in SCALAR_KINDS and c in SCALAR_CLASSES for k, c, v in E) and f.flags.get('labels','0') == '0' and f.flags.get('result-size','0') == '0' and f.flags.get('hidden','0') == '0' and all(not c['variadic'] or True for c in f.calls)
    if is_scalar: scalar_only += 1; scalar_entries += n
    for k in ('x87','int128','vectors','masks','segments','volatiles','labels','tables','asm','calls-twice','returns-twice','protector','lifetimes'):
        if f.flags.get(k, '0') not in ('0', ''): rare[k] += 1
    if any(c['variadic'] for c in f.calls): rare['calls-variadic'] += 1
    leader = [False]*(n+1); leader[0] = True
    targets = collections.defaultdict(list)
    for i, (k, c, v) in enumerate(E):
        if k in BR or k in JMP:
            t = int(v); leader[t] = True; targets[t].append(i)
            if i+1 <= n: leader[i+1] = True
        elif k in ('RETURN','JUMP_INDIRECT','TAIL_CALL'):
            if i+1 <= n: leader[i+1] = True
    starts = [i for i in range(n) if leader[i]]
    tot_blocks += len(starts)
    for a, b in zip(starts, starts[1:]+[n]): block_sizes.append(b-a)
    # preds: fallthrough + branch sources
    preds = collections.Counter()
    for i, (k, c, v) in enumerate(E):
        if k in BR:
            preds[int(v)] += 1; tot_edges += 2
            if i+1 < n: preds[i+1] += 1
        elif k in JMP:
            preds[int(v)] += 1; tot_edges += 1
        elif k not in TERM and i+1 < n and leader[i+1]:
            preds[i+1] += 1; tot_edges += 1
    joins += sum(1 for s in starts if preds[s] > 1)
    # loops: backward branches
    loops = {}
    for t, srcs in targets.items():
        bs = [s for s in srcs if s >= t]
        if bs:
            back += len(bs); loops[t] = max(bs)
    headers += len(loops)
    if loops: funcs_with_loops += 1
    # irregular: a jump from outside [h, b] into (h, b]
    irr = 0
    for h, b in loops.items():
        bad = False
        for t, srcs in targets.items():
            if h < t <= b and any(s < h or s > b for s in srcs): bad = True; break
        if bad: irr += 1
        loop_entries += b - h + 1
    irregular_loops += irr
    if irr: irregular_funcs += 1
    # locals stored inside each loop interval -> eager header phis (promotable locals only)
    promotable = [not (fl & 1) and sz == 0 for (c, fl, sz) in f.locals]
    promotable_locals += sum(promotable)
    stores_at = collections.defaultdict(list)
    defs = collections.Counter()
    for i, (k, c, v) in enumerate(E):
        if k in STORES_L:
            l = int(v); store_local += 1
            if l < len(promotable) and promotable[l]: stores_at[l].append(i); defs[l] += 1; promotable_writes += 1
        elif k == 'LOCAL':
            l = int(v); read_local += 1
            if l < len(promotable) and promotable[l]: promotable_reads += 1
    for l in range(len(promotable)):
        if promotable[l] and defs[l] + (1 if l < f.params else 0) == 1: single_def_locals += 1
    for h, b in loops.items():
        for l, idx in stores_at.items():
            if any(h <= i <= b for i in idx): eager_header_phis += 1
    # stack depth simulation
    depth = 0; ok = True; md = 0
    known = {0: 0}
    for i, (k, c, v) in enumerate(E):
        if leader[i]:
            if i in known: depth = known[i]
            else: known[i] = depth
            depth_leaders[min(depth, 4)] += 1
        if k in LEAF: depth += 1
        elif k == 'DUP': depth += 1
        elif k in BIN: depth -= 1
        elif k in UN: pass
        elif k in ('STORE',): depth -= 1
        elif k in ('SET',): depth -= 2
        elif k in ('STORE_LOCAL','STORE_GLOBAL'): pass
        elif k in ('SET_LOCAL','SET_GLOBAL','DISCARD'): depth -= 1
        elif k in ('CALL','TAIL_CALL'):
            ci = int(v.split()[0]) if v.split() and v.split()[0].isdigit() else 0
            if ci < len(f.calls):
                cc = f.calls[ci]; depth -= cc['args'] + (1 if cc['target'] == '(indirect)' else 0)
                if c != 'VOID' and k == 'CALL': depth += 1
        elif k in BR:
            depth -= 1; known.setdefault(int(v), depth)
        elif k == 'JUMP':
            known.setdefault(int(v), depth)
        elif k == 'JUMP_VALUE':
            jump_value += 1; known.setdefault(int(v), depth); depth -= 1
        elif k == 'RETURN':
            if c != 'VOID': depth -= 1
        elif k == 'COPY': depth -= 2
        elif k in ('ALLOCA',): pass
        elif k in ('STACK_RESTORE','JUMP_INDIRECT'): depth -= 1
        elif k in ('ATOMIC_RMW',): depth -= 1
        elif k in ('ATOMIC_CAS',): depth -= 1
        elif k in ('X86','FENCE'): ok = False
        md = max(md, depth)
        if depth < 0: ok = False
    if not ok: bad_depth += 1
    maxdepth_hist[min(md, 16)] += 1
    # conditions in truth normal form: CMP, CONST 0, NE, BRANCH
    for i, (k, c, v) in enumerate(E):
        if k in BR:
            cond_total += 1
            if i >= 3 and E[i-1][0] in ('NE','EQ') and E[i-2][0] == 'CONST' and E[i-2][2] == '0' and E[i-3][0] in ('EQ','NE','LT','LE','GT','GE'): cond_norm += 1
    for cc in f.calls: pass
    for k, c, v in E:
        if k in ('CALL','TAIL_CALL'):
            calls_total += 1
            ci = int(v.split()[0]) if v.split() and v.split()[0].isdigit() else 0
            if ci < len(f.calls):
                cc = f.calls[ci]
                if cc['target'] == '(indirect)': calls_indirect += 1
                elif cc['target'] in defined: calls_internal += 1
                if cc['variadic']: calls_variadic += 1

print(f"\nblocks {tot_blocks} ({N/tot_blocks:.2f} entries a block; median {statistics.median(block_sizes)}), edges {tot_edges}, joins (2+ predecessors) {joins} ({100*joins/tot_blocks:.1f}% of blocks)")
print(f"backward branches {back}, loop headers {headers}, functions with a loop {funcs_with_loops} ({100*funcs_with_loops/len(funcs):.1f}%), entries inside some loop interval (sum over loops, nests counted again) {loop_entries}")
print(f"loops entered other than at their header from outside their layout interval: {irregular_loops} in {irregular_funcs} functions")
print(f"stack depth at block starts: " + ", ".join(f"{d}{'+' if d==4 else ''}: {c}" for d, c in sorted(depth_leaders.items())) + f"; JUMP_VALUE {jump_value}; functions whose depth this script could not follow {bad_depth}")
print("max stack depth by function: " + ", ".join(f"{d}{'+' if d==16 else ''}: {c}" for d, c in sorted(maxdepth_hist.items())))
print(f"\nlocals read (LOCAL) {read_local} ({100*read_local/N:.1f}% of entries), stored {store_local} ({100*store_local/N:.1f}%); of promotable locals: reads {promotable_reads}, writes {promotable_writes}")
print(f"promotable locals {promotable_locals} of {tot_l}; with exactly one definition (a parameter never stored, or one store) {single_def_locals} ({100*single_def_locals/max(1,promotable_locals):.1f}%)")
print(f"loop-header phis if every promotable local stored in a loop's layout interval gets one: {eager_header_phis}")
print(f"\nconditional branches {cond_total}; behind compare, CONST 0, NE/EQ: {cond_norm} ({100*cond_norm/max(1,cond_total):.1f}%)")
print(f"calls {calls_total} ({N/max(1,calls_total):.1f} entries a call): indirect {calls_indirect} ({100*calls_indirect/max(1,calls_total):.1f}%), of a function this unit defines {calls_internal} ({100*calls_internal/max(1,calls_total):.1f}%), variadic {calls_variadic}")
print(f"\nfunctions with: " + ", ".join(f"{k} {v}" for k, v in sorted(rare.items())))
print(f"functions of scalar kinds and classes alone, no labels, no aggregate result: {scalar_only} ({100*scalar_only/len(funcs):.1f}%), their entries {scalar_entries} ({100*scalar_entries/N:.1f}%)")
