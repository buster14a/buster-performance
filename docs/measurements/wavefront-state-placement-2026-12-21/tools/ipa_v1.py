#!/usr/bin/env python3
# ipa.py TABLE.tab TABLE.txt CENSUS.bin [PREFIX]
# Interprocedural save placement on the engine's call graph, from the binary and one census:
#   - liveness of the general-purpose registers in every function, hence the registers live across each call;
#   - what each function saves (pushes and pops) and what it and its callees clobber;
#   - which executed saves no caller needs (dead saves), under a may-need analysis over all callers;
#   - per register, the minimum-weight cut that separates the call sites where it is live from the functions that
#     write it, with a save around a call site costing that site's executions and a save at a function's entry
#     costing its entries. That is the least save traffic any placement reaches with today's register assignment.
import collections
import struct
import sys

import numpy as np

sys.path.insert(0, __file__.rsplit("/", 1)[0])
import analyze  # noqa: E402

tab, txt, binf = sys.argv[1], sys.argv[2], sys.argv[3]
prefix = sys.argv[4] if len(sys.argv) > 4 else None
ins, funcs, texts, header, st, eng_ld, eng_st, age, age_all = analyze.load(tab, txt, binf)

F_COND, F_CALL, F_RET, F_IJMP, F_PUSH, F_POP, F_WFLAGS, F_RFLAGS, F_LOAD, F_STORE, F_UNDEC, F_JMP, F_ICALL, F_VSIB, F_FUNC, F_PUREMOV = [1 << i for i in range(16)]
GPR = ["rax", "rcx", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15"]
RSP = 1 << 4
ALL = 0xFFFF & ~RSP
SYSV_SAVED = sum(1 << GPR.index(r) for r in ("rbx", "rbp", "r12", "r13", "r14", "r15"))
SYSV_SCRATCH = ALL & ~SYSV_SAVED
ARGS = sum(1 << GPR.index(r) for r in ("rdi", "rsi", "rdx", "rcx", "r8", "r9"))
RET = (1 << 0) | (1 << 2)

def names(mask):
    return ",".join(GPR[i] for i in range(16) if mask >> i & 1)

n = len(ins)
addr = ins["addr"].astype(np.int64)
flags = ins["flags"].astype(np.int64)
rmask = ins["rmask"].astype(np.int64)
wmask = ins["wmask"].astype(np.int64)
target = ins["target"].astype(np.int64)
length = ins["len"].astype(np.int64)
count = st["count"].astype(np.int64)
index_of = {int(a): i for i, a in enumerate(addr)}

# functions as instruction ranges
starts = [i for i in range(n) if flags[i] & F_FUNC]
ends = starts[1:] + [n]
fn_of = np.zeros(n, dtype=np.int64)
fn_name = []
for k, (a, b) in enumerate(zip(starts, ends)):
    fn_of[a:b] = k
    fn_name.append(funcs[a])
nf = len(starts)
entries = np.array([count[a] for a in starts])

def reg_of_push_pop(i):
    t = texts[i]
    reg = t.split("%")[-1].strip() if "%" in t else ""
    return GPR.index(reg) if reg in GPR else -1

saved = [0] * nf       # registers the function pushes and pops itself
own_write = [0] * nf   # registers it writes otherwise
callees = [[] for _ in range(nf)]   # (site index, callee function or -1)
has_indirect_jump = [False] * nf
for k, (a, b) in enumerate(zip(starts, ends)):
    pushed = 0
    popped = 0
    for i in range(a, b):
        f = flags[i]
        if f & F_PUSH:
            r = reg_of_push_pop(i)
            if r >= 0:
                pushed |= 1 << r
        elif f & F_POP:
            r = reg_of_push_pop(i)
            if r >= 0:
                popped |= 1 << r
    saved[k] = pushed & popped & ~RSP
    w = 0
    for i in range(a, b):
        f = flags[i]
        if f & F_CALL:
            callee = -1
            if not (f & F_ICALL) and int(target[i]) in index_of:
                j = index_of[int(target[i])]
                if flags[j] & F_FUNC:
                    callee = int(fn_of[j])
            callees[k].append((i, callee))
        elif f & F_POP and reg_of_push_pop(i) >= 0 and (saved[k] >> reg_of_push_pop(i)) & 1:
            pass
        elif f & (F_PUSH | F_RET):
            pass
        else:
            w |= int(wmask[i])
        if f & F_IJMP:
            has_indirect_jump[k] = True
        # a jump out of the function is a tail call
        if (f & (F_JMP | F_COND)) and int(target[i]) in index_of:
            j = index_of[int(target[i])]
            if fn_of[j] != k and (flags[j] & F_FUNC):
                callees[k].append((i, int(fn_of[j])))
    own_write[k] = w & ~RSP

# net clobbers, bottom-up to a fixed point (the call graph has no recursion; glibc's may)
clobber = [own_write[k] & ~saved[k] for k in range(nf)]
changed = True
rounds = 0
while changed and rounds < 64:
    changed = False
    rounds += 1
    for k in range(nf):
        c = own_write[k]
        for (_, h) in callees[k]:
            c |= clobber[h] if h >= 0 else SYSV_SCRATCH
        c &= ~saved[k]
        if c != clobber[k]:
            clobber[k] = c
            changed = True

# liveness per function. Two passes over the call graph, callees first: the registers a function reads before it
# writes them (its arguments), then full liveness with those as each call's uses.
def call_target(i):
    h = -1
    f = int(flags[i])
    if not (f & F_ICALL) and int(target[i]) in index_of and (flags[index_of[int(target[i])]] & F_FUNC):
        h = int(fn_of[index_of[int(target[i])]])
    return h

def liveness(k, arguments_only, entry_use):
    a = starts[k]
    b = ends[k]
    m = b - a
    succ = [[] for _ in range(m)]
    exit_live = [0] * m
    use = [0] * m
    define = [0] * m
    has_pred = [False] * m
    has_pred[0] = True
    for x in range(m):
        i = a + x
        f = int(flags[i])
        if f & (F_JMP | F_COND):
            t = int(target[i])
            if t in index_of and a <= index_of[t] < b:
                has_pred[index_of[t] - a] = True
        falls = not (f & (F_JMP | F_RET | F_IJMP)) or (f & F_COND)
        if texts[i].startswith(("ud2", "hlt")):
            falls = False
        if falls and x + 1 < m:
            has_pred[x + 1] = True
    orphans = [x for x in range(m) if not has_pred[x] and not texts[a + x].startswith(("nop", "int3", "xchg", "data16", "cs"))]
    preserved = 0 if arguments_only else (SYSV_SAVED | saved[k])
    for x in range(m):
        i = a + x
        f = int(flags[i])
        use[x] = int(rmask[i]) & ~RSP
        define[x] = int(wmask[i]) & ~RSP
        if f & F_RET:
            exit_live[x] = 0 if arguments_only else (RET | preserved)
        elif f & F_PUSH:
            r = reg_of_push_pop(i)
            if arguments_only and r >= 0 and (saved[k] >> r) & 1:
                use[x] = 0
        elif f & F_CALL:
            h = call_target(i)
            define[x] = (clobber[h] if h >= 0 else SYSV_SCRATCH) | RET
            use[x] = (int(rmask[i]) & ~RSP) | (entry_use[h] if h >= 0 and entry_use[h] is not None else ARGS)
            if x + 1 < m:
                succ[x].append(x + 1)
        elif f & F_IJMP:
            if orphans:
                succ[x].extend(orphans)
            else:
                exit_live[x] = ARGS | preserved
        elif f & (F_JMP | F_COND):
            t = int(target[i])
            if t in index_of and a <= index_of[t] < b:
                succ[x].append(index_of[t] - a)
            else:
                h = int(fn_of[index_of[t]]) if t in index_of and (flags[index_of[t]] & F_FUNC) else -1
                exit_live[x] = (entry_use[h] if h >= 0 and entry_use[h] is not None else ARGS) | preserved  # a tail call
            if (f & F_COND) and x + 1 < m:
                succ[x].append(x + 1)
        else:
            if texts[i].startswith(("ud2", "hlt")):
                pass
            elif x + 1 < m:
                succ[x].append(x + 1)
            else:
                exit_live[x] = ARGS | preserved
    live_in = [0] * m
    live_out = list(exit_live)
    work = True
    while work:
        work = False
        for x in range(m - 1, -1, -1):
            out = exit_live[x]
            for s2 in succ[x]:
                out |= live_in[s2]
            new_in = use[x] | (out & ~define[x])
            if out != live_out[x] or new_in != live_in[x]:
                live_out[x] = out
                live_in[x] = new_in
                work = True
    return live_in, live_out

# callees first
order_post = []
state = [0] * nf
for root in range(nf):
    if state[root]:
        continue
    stack = [(root, 0)]
    state[root] = 1
    while stack:
        k, pos = stack[-1]
        if pos < len(callees[k]):
            stack[-1] = (k, pos + 1)
            h = callees[k][pos][1]
            if h >= 0 and state[h] == 0:
                state[h] = 1
                stack.append((h, 0))
        else:
            stack.pop()
            order_post.append(k)
entry_use = [None] * nf
for k in order_post:
    live_in, _ = liveness(k, True, entry_use)
    entry_use[k] = live_in[0] if live_in else 0
live_after_call = {}
for k in range(nf):
    _, live_out = liveness(k, False, entry_use)
    a = starts[k]
    for x in range(ends[k] - a):
        if flags[a + x] & F_CALL:
            live_after_call[a + x] = live_out[x] & ~RET

# may-need: registers that hold a live value of some frame above, per function, over all callers
callers = [[] for _ in range(nf)]
for k in range(nf):
    for (i, h) in callees[k]:
        if h >= 0:
            callers[h].append((i, k))
need = [0] * nf
for k in range(nf):
    if not callers[k]:
        need[k] = SYSV_SAVED  # reached from outside the direct call graph (a pointer, glibc, the start)
changed = True
rounds = 0
while changed and rounds < 64:
    changed = False
    rounds += 1
    for k in range(nf):
        v = need[k]
        for (i, f) in callers[k]:
            v |= live_after_call.get(i, (SYSV_SAVED | saved[f]) if (flags[i] & (F_JMP | F_COND)) else 0) | (need[f] & ~saved[f])
        if v != need[k]:
            need[k] = v
            changed = True

is_engine = [name.startswith(("wf_", "host_tier")) for name in fn_name]
push_dyn = np.zeros(nf, dtype=np.int64)
for i in range(n):
    if flags[i] & F_PUSH and reg_of_push_pop(i) >= 0:
        push_dyn[fn_of[i]] += count[i]

print("functions", nf, "engine functions", sum(is_engine), "with an indirect jump", sum(has_indirect_jump))
tot_push = int(push_dyn.sum())
eng_push = int(sum(push_dyn[k] for k in range(nf) if is_engine[k]))
print("register pushes executed: %d, in engine functions %d" % (tot_push, eng_push))

# dead saves: per call edge, the callee's saved registers that the edge's context does not need
dead = 0
needed = 0
dead_by_fn = collections.Counter()
for k in range(nf):
    if not is_engine[k] or saved[k] == 0 or entries[k] == 0:
        continue
    seen = 0
    for (i, f) in callers[k]:
        if not (flags[i] & F_CALL):
            continue
        ctx = live_after_call.get(i, 0) | (need[f] & ~saved[f])
        d = bin(saved[k] & ~ctx).count("1")
        dead += int(count[i]) * d
        needed += int(count[i]) * bin(saved[k] & ctx).count("1")
        dead_by_fn[k] += int(count[i]) * d
        seen += int(count[i])
    if seen < entries[k]:
        # entries not through a direct call (a pointer, a tail jump): assume the C convention's saved registers are needed
        rest = int(entries[k] - seen)
        d = bin(saved[k] & ~SYSV_SAVED).count("1")
        dead += rest * d
        needed += rest * bin(saved[k] & SYSV_SAVED).count("1")
print("saves at entry (pushes of registers also popped), by need of the calling context: needed %d, dead %d (%.1f%% of them)" % (needed, dead, 100.0 * dead / max(1, dead + needed)))
print("largest dead saves:")
for k, v in dead_by_fn.most_common(18):
    print("  %-40s entries %8d saved %-44s dead pushes %8d" % (fn_name[k], entries[k], names(saved[k]), v))

# minimum cut per register
def max_flow(nodes, edges, s, t):
    # Dinic on a small graph; edges are (u, v, capacity)
    graph = [[] for _ in range(nodes)]
    for (u, v, c) in edges:
        graph[u].append([v, c, len(graph[v])])
        graph[v].append([u, 0, len(graph[u]) - 1])
    flow = 0
    while True:
        level = [-1] * nodes
        level[s] = 0
        queue = collections.deque([s])
        while queue:
            u = queue.popleft()
            for (v, c, _) in graph[u]:
                if c > 0 and level[v] < 0:
                    level[v] = level[u] + 1
                    queue.append(v)
        if level[t] < 0:
            break
        it = [0] * nodes
        def dfs(u, pushed):
            if u == t:
                return pushed
            while it[u] < len(graph[u]):
                e = graph[u][it[u]]
                v, c, rev = e
                if c > 0 and level[v] == level[u] + 1:
                    got = dfs(v, min(pushed, c))
                    if got > 0:
                        e[1] -= got
                        graph[v][rev][1] += got
                        return got
                it[u] += 1
            return 0
        while True:
            got = dfs(s, 1 << 60)
            if got == 0:
                break
            flow += got
    reach = [False] * nodes
    reach[s] = True
    queue = collections.deque([s])
    while queue:
        u = queue.popleft()
        for (v, c, _) in graph[u]:
            if c > 0 and not reach[v]:
                reach[v] = True
                queue.append(v)
    return flow, reach

sys.setrecursionlimit(100000)
INF = 1 << 50
print("per register: saves executed at entries today, the minimum cut, and the cut with every site and entry forced as today")
total_today = 0
total_cut = 0
kept_entry = [0] * nf
dropped_entry = [0] * nf
rows = []
for r in range(16):
    if r == 4:
        continue
    bit = 1 << r
    # nodes: 0 source, 1 sink, 2+2k function in, 3+2k function out, then one per exposed site
    edges = []
    site_node = 2 + 2 * nf
    today = 0
    for k in range(nf):
        if saved[k] & bit:
            today += int(entries[k])
        edges.append((2 + 2 * k, 3 + 2 * k, int(entries[k])))
        if own_write[k] & bit:
            edges.append((3 + 2 * k, 1, INF))
        for (i, h) in callees[k]:
            if h < 0:
                continue
            exposed = live_after_call.get(i, 0) & bit
            if exposed:
                edges.append((0, site_node, INF))
                edges.append((site_node, 2 + 2 * h, int(count[i])))
                site_node += 1
            else:
                edges.append((3 + 2 * k, 2 + 2 * h, INF))
    cut, reach = max_flow(site_node, edges, 0, 1)
    for k in range(nf):
        if saved[k] & bit:
            if reach[2 + 2 * k] and not reach[3 + 2 * k]:
                kept_entry[k] |= bit      # the cut keeps this save at the function's entry
            else:
                dropped_entry[k] |= bit   # the cut pays for it elsewhere (at call sites, deeper, or nowhere)
    rows.append((GPR[r], today, cut))
    total_today += today
    total_cut += cut
    print("  %-4s saves today %9d   minimum cut %9d" % (GPR[r], today, cut))
print("  all  saves today %9d   minimum cut %9d (%.1f%%)" % (total_today, total_cut, 100.0 * total_cut / max(1, total_today)))

# rounding to the conventions clang has: a function whose saves the cut mostly drops becomes preserve_none (it saves
# nothing; its callers see its exact clobbers with -enable-ipra). Functions entered other than by a direct call, and
# those that already preserve more than the C convention (preserve_most), are left alone.
direct_entries = [0] * nf
for k in range(nf):
    for (i, f) in callers[k]:
        direct_entries[k] += int(count[i]) if (flags[i] & F_CALL) else 0
selected = []
for k in range(nf):
    if not is_engine[k] or entries[k] == 0 or saved[k] == 0:
        continue
    if saved[k] & ~SYSV_SAVED:
        continue
    if direct_entries[k] < entries[k]:
        continue
    kept = bin(kept_entry[k]).count("1")
    dropped = bin(dropped_entry[k]).count("1")
    if dropped > kept:
        selected.append((int(entries[k]) * (dropped - kept), fn_name[k], kept, dropped, int(entries[k])))
selected.sort(reverse=True)
print("functions the cut would make save-free: %d" % len(selected))
for row in selected[:25]:
    print("  %-40s entries %8d cut keeps %d drops %d" % (row[1], row[4], row[2], row[3]))
if prefix:
    with open(prefix + ".select.txt", "w") as f:
        for row in selected:
            f.write("%s\t%d\t%d\t%d\n" % (row[1], row[4], row[2], row[3]))

# call edges with the most live registers that the callee's subtree clobbers nothing of today (already free), and the
# exposure a callee without saved registers would create
print("largest functions by saves executed, with the registers live at their callers' sites:")
order = sorted(range(nf), key=lambda k: -int(push_dyn[k]))
for k in order[:24]:
    live_hist = collections.Counter()
    for (i, f) in callers[k]:
        if flags[i] & F_CALL:
            live_hist[bin(live_after_call.get(i, 0)).count("1")] += int(count[i])
    avg_live = sum(a * b for a, b in live_hist.items()) / max(1, sum(live_hist.values()))
    print("  %-40s entries %8d pushes %8d saved %2d own-write %2d clobber-with-callees %2d live at callers %.1f" % (
        fn_name[k], entries[k], push_dyn[k], bin(saved[k]).count("1"), bin(own_write[k]).count("1"), bin(clobber[k] | saved[k]).count("1"), avg_live))
if prefix:
    with open(prefix + ".ipa.tsv", "w") as f:
        f.write("function\tentries\tpushes\tsaved\town_write\tclobber\tneed\n")
        for k in range(nf):
            if entries[k]:
                f.write("%s\t%d\t%d\t%s\t%s\t%s\t%s\n" % (fn_name[k], entries[k], push_dyn[k], names(saved[k]), names(own_write[k]), names(clobber[k]), names(need[k])))
if "--debug" in sys.argv:
    for r in (8, 1):
        bit = 1 << r
        rowsd = []
        for k in range(nf):
            for (i, h) in callees[k]:
                if h >= 0 and (live_after_call.get(i, 0) & bit) and count[i]:
                    rowsd.append((int(count[i]), fn_name[k], fn_name[h], bool(clobber[h] & bit), bool(saved[h] & bit), bool(own_write[h] & bit), "%x" % addr[i], texts[i]))
        rowsd.sort(reverse=True)
        print(GPR[r])
        for row in rowsd[:12]:
            print("   ", row)

# How over-subscribed are the calls? A call needs no save at all when the caller's live registers and the registers
# the callee's subtree writes fit in the fifteen together (with exact masks and a free choice of registers).
uses = [own_write[k] for k in range(nf)]
for k in order_post:
    u = own_write[k]
    for (_, h) in callees[k]:
        u |= uses[h] if h >= 0 else SYSV_SCRATCH
    uses[k] = u
hist_all = collections.Counter()
hist_own = collections.Counter()
calls_total = 0
live_hist = collections.Counter()
for k in range(nf):
    if not is_engine[k]:
        continue
    for (i, h) in callees[k]:
        if h < 0 or not (flags[i] & F_CALL) or count[i] == 0:
            continue
        live = bin(live_after_call.get(i, 0)).count("1")
        calls_total += int(count[i])
        live_hist[live] += int(count[i])
        hist_all[live + bin(uses[h]).count("1") <= 15] += int(count[i])
        hist_own[live + bin(own_write[h]).count("1") <= 15] += int(count[i])
print("direct calls from engine functions executed: %d" % calls_total)
print("  registers live across the call (today's code): " + " ".join("%d:%.0f%%" % (a, 100.0 * b / calls_total) for a, b in sorted(live_hist.items())))
print("  live registers plus the registers the callee and everything below it write fit in 15: %.1f%% of calls" % (100.0 * hist_all[True] / max(1, calls_total)))
print("  live registers plus the registers the callee itself writes fit in 15: %.1f%% of calls" % (100.0 * hist_own[True] / max(1, calls_total)))
for a in sys.argv:
    if a.startswith("--callees="):
        k = fn_name.index(a.split("=", 1)[1])
        print("calls made by %s (entries %d):" % (fn_name[k], entries[k]))
        agg = collections.defaultdict(lambda: [0, 0, 0])
        for (i, h) in callees[k]:
            if count[i]:
                key = fn_name[h] if h >= 0 else "(indirect)"
                agg[key][0] += int(count[i])
                agg[key][1] += int(count[i]) * bin(live_after_call.get(i, 0)).count("1")
                agg[key][2] = h
        for key, (c, lv, h) in sorted(agg.items(), key=lambda kv: -kv[1][0]):
            print("  %-36s calls %8d  live across %.1f  callee saves %-2d (%s) clobbers %d" % (key, c, lv / c, bin(saved[h]).count("1") if h >= 0 else 0, "preserve_most" if h >= 0 and (saved[h] & ~SYSV_SAVED) else "C", bin(clobber[h]).count("1") if h >= 0 else 9))

if "--occupancy" in sys.argv:
    # How many of the fifteen registers hold a live value where the code reloads a stack slot or runs at all?
    cls0 = st["cls"][:, 0].astype(np.int64)
    occ_all = collections.Counter()
    occ_reload = collections.Counter()
    per_fn = collections.defaultdict(lambda: [0, 0, 0, 0])
    for k in range(nf):
        if not is_engine[k] or entries[k] == 0:
            continue
        live_in, live_out = liveness(k, False, entry_use)
        a = starts[k]
        for x in range(ends[k] - a):
            i = a + x
            c = int(count[i])
            if c == 0:
                continue
            busy = bin(live_in[x] | live_out[x]).count("1")
            occ_all[busy] += c
            per_fn[k][0] += c
            per_fn[k][1] += c * busy
            f = int(flags[i])
            if (f & F_PUREMOV) and (f & F_LOAD) and cls0[i] and "(%rsp)" in texts[i] and "mm" not in texts[i]:
                occ_reload[busy] += c
                per_fn[k][2] += c
                per_fn[k][3] += c * busy
    ta = sum(occ_all.values())
    tr = sum(occ_reload.values())
    print("registers holding a live value (of 15), share of executed instructions: " + " ".join("%d:%.0f%%" % (b, 100.0 * v / ta) for b, v in sorted(occ_all.items())))
    print("the same at reloads of a stack slot into a register (%d executed): " % tr + " ".join("%d:%.0f%%" % (b, 100.0 * v / tr) for b, v in sorted(occ_reload.items())))
    print("reloads executed with at least two registers free: %.1f%%; at least four free: %.1f%%" % (100.0 * sum(v for b, v in occ_reload.items() if b <= 13) / tr, 100.0 * sum(v for b, v in occ_reload.items() if b <= 11) / tr))
    print("%-36s %10s %8s %9s %8s" % ("function", "insns", "mean busy", "reloads", "busy there"))
    for k, v in sorted(per_fn.items(), key=lambda kv: -kv[1][2])[:16]:
        print("%-36s %10d %8.1f %9d %8.1f" % (fn_name[k], v[0], v[1] / v[0], v[2], v[3] / max(1, v[2])))
