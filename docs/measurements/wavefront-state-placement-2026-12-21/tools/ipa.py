#!/usr/bin/env python3
# ipa.py TABLE.tab TABLE.txt CENSUS.bin [PREFIX] [--occupancy] [--callees=FUNCTION]
#
# Register saves on the engine's call graph, from the binary and one census (executions per instruction):
#   - liveness of the fifteen allocatable general-purpose registers in every function, in two modes: "own", the
#     function's own values only, and "convention", with the C convention's callee-saved registers that it does not
#     save live through it (what it can use without adding a save);
#   - what each function saves (pushes and pops of one register), what it writes otherwise, and what it and every
#     function below it write without saving (its clobbers);
#   - which saves at entry protect a register that no frame above holds a live value in (dead saves);
#   - per register, the minimum-weight cut that separates every live value from every writer: a save around a call
#     site costs the site's executions, a save at a function's entry its entries. Functions entered other than by a
#     direct call (the start, callbacks) owe their callers the C convention's six; libc's functions are fixed;
#   - the cut rounded to clang's conventions: functions whose saves the cut mostly drops become preserve_none;
#   - --occupancy: how many registers hold a live value where the code reloads a stack slot;
#   - --callees=F: F's calls, with the registers live across them.
# The call graph has no recursion (buster's CI rule), so liveness runs callees first and the cut is a max-flow on a DAG.
import collections
import sys

import numpy as np

sys.path.insert(0, __file__.rsplit("/", 1)[0])
import analyze  # noqa: E402

positional = [a for a in sys.argv[1:] if not a.startswith("--")]
options = [a for a in sys.argv[1:] if a.startswith("--")]
tab, txt, binf = positional[0], positional[1], positional[2]
prefix = positional[3] if len(positional) > 3 else None
ins, funcs, texts, header, st, eng_ld, eng_st, age, age_all = analyze.load(tab, txt, binf)

F_COND, F_CALL, F_RET, F_IJMP, F_PUSH, F_POP, F_WFLAGS, F_RFLAGS, F_LOAD, F_STORE, F_UNDEC, F_JMP, F_ICALL, F_VSIB, F_FUNC, F_PUREMOV = [1 << i for i in range(16)]
GPR = ["rax", "rcx", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15"]
RSP = 1 << 4
ALL = 0xFFFF & ~RSP
SYSV_SAVED = sum(1 << GPR.index(r) for r in ("rbx", "rbp", "r12", "r13", "r14", "r15"))
SYSV_SCRATCH = ALL & ~SYSV_SAVED
ARGS = sum(1 << GPR.index(r) for r in ("rdi", "rsi", "rdx", "rcx", "r8", "r9"))
RET = (1 << 0) | (1 << 2)
INF = 1 << 50


def names(mask):
    return ",".join(GPR[i] for i in range(16) if mask >> i & 1)


def popcount(mask):
    return bin(mask).count("1")


n = len(ins)
addr = ins["addr"].astype(np.int64)
flags = ins["flags"].astype(np.int64)
rmask = ins["rmask"].astype(np.int64)
wmask = ins["wmask"].astype(np.int64)
target = ins["target"].astype(np.int64)
count = st["count"].astype(np.int64)
taken = st["taken"].astype(np.int64)
index_of = {int(a): i for i, a in enumerate(addr)}

starts = [i for i in range(n) if flags[i] & F_FUNC]
ends = starts[1:] + [n]
fn_of = np.zeros(n, dtype=np.int64)
fn_name = []
for k, (a, b) in enumerate(zip(starts, ends)):
    fn_of[a:b] = k
    fn_name.append(funcs[a])
nf = len(starts)
entries = np.array([count[a] for a in starts])
is_engine = [name.startswith(("wf_", "host_tier")) for name in fn_name]


def reg_of_push_pop(i):
    t = texts[i]
    reg = t.split("%")[-1].strip() if "%" in t else ""
    return GPR.index(reg) if reg in GPR else -1


def function_at(t):
    # the function that starts at address t, or -1
    j = index_of.get(int(t), -1)
    return int(fn_of[j]) if j >= 0 and (flags[j] & F_FUNC) else -1


saved = [0] * nf
own_write = [0] * nf
callees = [[] for _ in range(nf)]   # (instruction, callee or -1 for an unknown one, "call" or "jump")
for k, (a, b) in enumerate(zip(starts, ends)):
    pushed = 0
    popped = 0
    for i in range(a, b):
        r = reg_of_push_pop(i) if flags[i] & (F_PUSH | F_POP) else -1
        if r >= 0 and flags[i] & F_PUSH:
            pushed |= 1 << r
        elif r >= 0:
            popped |= 1 << r
    saved[k] = pushed & popped & ~RSP
    w = 0
    for i in range(a, b):
        f = int(flags[i])
        if f & F_CALL:
            callees[k].append((i, -1 if f & F_ICALL else function_at(target[i]), "call"))
        elif f & (F_PUSH | F_RET):
            pass
        elif f & F_POP and reg_of_push_pop(i) >= 0 and (saved[k] >> reg_of_push_pop(i)) & 1:
            pass
        else:
            w |= int(wmask[i])
        if (f & (F_JMP | F_COND)) and not (f & F_CALL):
            h = function_at(target[i])
            if h >= 0 and h != k:
                callees[k].append((i, h, "jump"))
    own_write[k] = w & ~RSP

callers = [[] for _ in range(nf)]
for k in range(nf):
    for (i, h, kind) in callees[k]:
        if h >= 0:
            callers[h].append((i, k, kind))

# net clobbers, to a fixed point (glibc may recurse; the engine does not)
clobber = [own_write[k] & ~saved[k] for k in range(nf)]
changed = True
while changed:
    changed = False
    for k in range(nf):
        c = own_write[k]
        for (_, h, _) in callees[k]:
            c |= clobber[h] if h >= 0 else SYSV_SCRATCH
        c &= ~saved[k]
        if c != clobber[k]:
            clobber[k] = c
            changed = True

# registers each function and everything below it write at all, saved or not
writes_below = list(own_write)
changed = True
while changed:
    changed = False
    for k in range(nf):
        u = own_write[k]
        for (_, h, _) in callees[k]:
            u |= writes_below[h] if h >= 0 else SYSV_SCRATCH
        if u != writes_below[k]:
            writes_below[k] = u
            changed = True

order_post = []
state = [0] * nf
for start in range(nf):
    if state[start]:
        continue
    stack = [(start, 0)]
    state[start] = 1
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


def liveness(k, mode):
    # mode: "args" (registers read before written: the function's arguments), "own", "convention"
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
    # a jump table's targets: the blocks nothing else reaches
    orphans = [x for x in range(m) if not has_pred[x] and not texts[a + x].startswith(("nop", "int3", "xchg", "data16", "cs"))]
    preserved = (SYSV_SAVED | saved[k]) if mode == "convention" else 0
    for x in range(m):
        i = a + x
        f = int(flags[i])
        use[x] = int(rmask[i]) & ~RSP
        define[x] = int(wmask[i]) & ~RSP
        if f & F_RET:
            exit_live[x] = 0 if mode == "args" else (RET | preserved)
        elif f & F_PUSH:
            r = reg_of_push_pop(i)
            if mode == "args" and r >= 0 and (saved[k] >> r) & 1:
                use[x] = 0
        elif f & F_CALL:
            h = -1 if f & F_ICALL else function_at(target[i])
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
                h = function_at(t)
                exit_live[x] = (entry_use[h] if h >= 0 and entry_use[h] is not None else ARGS) | preserved
            if (f & F_COND) and x + 1 < m:
                succ[x].append(x + 1)
        elif texts[i].startswith(("ud2", "hlt")):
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
            for s in succ[x]:
                out |= live_in[s]
            new_in = use[x] | (out & ~define[x])
            if out != live_out[x] or new_in != live_in[x]:
                live_out[x] = out
                live_in[x] = new_in
                work = True
    return live_in, live_out


for k in order_post:
    live_in, _ = liveness(k, "args")
    entry_use[k] = live_in[0] if live_in else 0

live_own = {}
for k in range(nf):
    if not is_engine[k]:
        continue
    _, live_out = liveness(k, "own")
    a = starts[k]
    for x in range(ends[k] - a):
        if flags[a + x] & F_CALL:
            live_own[a + x] = live_out[x] & ~RET

# entries by direct calls and tail jumps; the rest come from outside the direct call graph
direct = np.zeros(nf, dtype=np.int64)
called_by_libc = [False] * nf
for h in range(nf):
    for (i, f, kind) in callers[h]:
        if not is_engine[f]:
            called_by_libc[h] = True
        if kind == "call":
            direct[h] += count[i]
        elif flags[i] & F_COND:
            direct[h] += taken[i]
        else:
            direct[h] += count[i]
root = [is_engine[k] and (not callers[k] or called_by_libc[k] or direct[k] < entries[k]) for k in range(nf)]

# need: registers some frame above holds a live value in, over all callers
need = [SYSV_SAVED if root[k] else 0 for k in range(nf)]
changed = True
while changed:
    changed = False
    for k in range(nf):
        if not is_engine[k]:
            continue
        v = SYSV_SAVED if root[k] else 0
        for (i, f, kind) in callers[k]:
            if not is_engine[f]:
                continue
            v |= (live_own.get(i, 0) if kind == "call" else 0) | (need[f] & ~saved[f])
        if v != need[k]:
            need[k] = v
            changed = True

push_dyn = np.zeros(nf, dtype=np.int64)
for i in range(n):
    if flags[i] & F_PUSH and reg_of_push_pop(i) >= 0:
        push_dyn[fn_of[i]] += count[i]
print("functions %d, engine functions %d, entered from outside the direct call graph %d (executed %d)" % (
    nf, sum(is_engine), sum(root), sum(1 for k in range(nf) if root[k] and entries[k])))
print("register pushes executed: %d, in engine functions %d" % (int(push_dyn.sum()), int(sum(push_dyn[k] for k in range(nf) if is_engine[k]))))

# dead saves, per call edge
dead = 0
needed = 0
dead_by_fn = collections.Counter()
for k in range(nf):
    if not is_engine[k] or saved[k] == 0 or entries[k] == 0:
        continue
    seen = 0
    for (i, f, kind) in callers[k]:
        if not is_engine[f]:
            continue
        times = int(count[i]) if kind == "call" or not (flags[i] & F_COND) else int(taken[i])
        ctx = (live_own.get(i, 0) if kind == "call" else 0) | (need[f] & ~saved[f])
        d = popcount(saved[k] & ~ctx)
        dead += times * d
        needed += times * popcount(saved[k] & ctx)
        dead_by_fn[k] += times * d
        seen += times
    if seen < entries[k]:
        rest = int(entries[k] - seen)
        dead += rest * popcount(saved[k] & ~SYSV_SAVED)
        needed += rest * popcount(saved[k] & SYSV_SAVED)
        dead_by_fn[k] += rest * popcount(saved[k] & ~SYSV_SAVED)
print("saves at the entries of engine functions: %d; protecting a register no frame above holds a live value in: %d (%.1f%%)" % (
    needed + dead, dead, 100.0 * dead / max(1, dead + needed)))
print("largest dead saves:")
for k, v in dead_by_fn.most_common(16):
    print("  %-40s entries %8d saved %-30s dead %8d" % (fn_name[k], entries[k], names(saved[k]), v))


def max_flow(nodes, edges, s, t):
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
            got = dfs(s, INF)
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
kept_entry = [0] * nf
dropped_entry = [0] * nf
total_today = 0
total_cut = 0
print("per register, engine functions: saves at entries today and the minimum cut")
for r in range(16):
    if r == 4:
        continue
    bit = 1 << r
    edges = []
    site = 2 + 2 * nf
    today = 0
    for k in range(nf):
        node_in = 2 + 2 * k
        node_out = 3 + 2 * k
        if not is_engine[k]:
            if not (saved[k] & bit) and (clobber[k] & bit):
                edges.append((node_in, 1, INF))
            continue
        if saved[k] & bit:
            today += int(entries[k])
        edges.append((node_in, node_out, int(entries[k])))
        if own_write[k] & bit:
            edges.append((node_out, 1, INF))
        if root[k] and (SYSV_SAVED & bit):
            edges.append((0, node_in, INF))
        for (i, h, kind) in callees[k]:
            if h < 0:
                continue
            if kind == "call" and (live_own.get(i, 0) & bit):
                edges.append((0, site, INF))
                edges.append((site, 2 + 2 * h, int(count[i])))
                site += 1
            else:
                edges.append((node_out, 2 + 2 * h, INF))
    cut, reach = max_flow(site, edges, 0, 1)
    for k in range(nf):
        if is_engine[k] and saved[k] & bit:
            if reach[2 + 2 * k] and not reach[3 + 2 * k]:
                kept_entry[k] |= bit
            else:
                dropped_entry[k] |= bit
    total_today += today
    total_cut += cut
    print("  %-4s today %9d   cut %9d" % (GPR[r], today, cut))
print("  all  today %9d   cut %9d (%.1f%%): %d instructions fewer, a push and a pop each" % (
    total_today, total_cut, 100.0 * total_cut / max(1, total_today), 2 * (total_today - total_cut)))

selected = []
for k in range(nf):
    if not is_engine[k] or entries[k] == 0 or saved[k] == 0 or root[k] or (saved[k] & ~SYSV_SAVED):
        continue
    kept = popcount(kept_entry[k])
    dropped = popcount(dropped_entry[k])
    if dropped > kept:
        selected.append((int(entries[k]) * (dropped - kept), fn_name[k], kept, dropped, int(entries[k])))
selected.sort(reverse=True)
print("functions the cut makes save-free (preserve_none): %d" % len(selected))
for row in selected[:20]:
    print("  %-40s entries %8d cut keeps %d drops %d" % (row[1], row[4], row[2], row[3]))

calls_total = 0
live_hist = collections.Counter()
fit_below = 0
fit_own = 0
for k in range(nf):
    if not is_engine[k]:
        continue
    for (i, h, kind) in callees[k]:
        if h < 0 or kind != "call" or count[i] == 0:
            continue
        live = popcount(live_own.get(i, 0))
        c = int(count[i])
        calls_total += c
        live_hist[live] += c
        fit_below += c if live + popcount(writes_below[h]) <= 15 else 0
        fit_own += c if live + popcount(own_write[h]) <= 15 else 0
print("direct calls from engine functions executed: %d" % calls_total)
print("  caller's own registers live across the call: " + " ".join("%d:%.0f%%" % (a, 100.0 * b / calls_total) for a, b in sorted(live_hist.items())))
print("  mean %.2f" % (sum(a * b for a, b in live_hist.items()) / max(1, calls_total)))
print("  those plus the registers the callee and everything below it write fit in 15: %.1f%% of calls" % (100.0 * fit_below / max(1, calls_total)))
print("  those plus the registers the callee itself writes fit in 15: %.1f%% of calls" % (100.0 * fit_own / max(1, calls_total)))

if "--occupancy" in options:
    cls0 = st["cls"][:, 0].astype(np.int64)
    occ_all = collections.Counter()
    occ_reload = collections.Counter()
    per_fn = collections.defaultdict(lambda: [0, 0, 0, 0])
    for k in range(nf):
        if not is_engine[k] or entries[k] == 0:
            continue
        live_in, live_out = liveness(k, "convention")
        a = starts[k]
        for x in range(ends[k] - a):
            i = a + x
            c = int(count[i])
            if c == 0:
                continue
            busy = popcount(live_in[x] | live_out[x])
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
    print("registers busy (a live value, or a callee-saved register the function does not save), of 15, by executed instruction:")
    print("  " + " ".join("%d:%.0f%%" % (b, 100.0 * v / ta) for b, v in sorted(occ_all.items())))
    print("at reloads of a stack slot into a general-purpose register (%d executed):" % tr)
    print("  " + " ".join("%d:%.0f%%" % (b, 100.0 * v / tr) for b, v in sorted(occ_reload.items())))
    print("reloads with at least two registers free: %.1f%%; at least four: %.1f%%" % (
        100.0 * sum(v for b, v in occ_reload.items() if b <= 13) / tr, 100.0 * sum(v for b, v in occ_reload.items() if b <= 11) / tr))
    print("%-36s %10s %9s %9s %9s" % ("function", "insns", "mean busy", "reloads", "busy there"))
    for k, v in sorted(per_fn.items(), key=lambda kv: -kv[1][2])[:16]:
        print("%-36s %10d %9.1f %9d %9.1f" % (fn_name[k], v[0], v[1] / v[0], v[2], v[3] / max(1, v[2])))

for o in options:
    if o.startswith("--callees="):
        k = fn_name.index(o.split("=", 1)[1])
        print("calls made by %s (entries %d):" % (fn_name[k], entries[k]))
        agg = collections.defaultdict(lambda: [0, 0, -1])
        for (i, h, kind) in callees[k]:
            if count[i] and kind == "call":
                key = fn_name[h] if h >= 0 else "(indirect)"
                agg[key][0] += int(count[i])
                agg[key][1] += int(count[i]) * popcount(live_own.get(i, 0))
                agg[key][2] = h
        for key, (c, lv, h) in sorted(agg.items(), key=lambda kv: -kv[1][0]):
            convention = "preserve_most" if h >= 0 and (saved[h] & ~SYSV_SAVED) else "C"
            print("  %-36s calls %8d  own live across %.1f  callee saves %-2d (%s) clobbers %d" % (
                key, c, lv / c, popcount(saved[h]) if h >= 0 else 0, convention, popcount(clobber[h]) if h >= 0 else 9))

if prefix:
    with open(prefix + ".select.txt", "w") as f:
        for row in selected:
            f.write("%s\t%d\t%d\t%d\n" % (row[1], row[4], row[2], row[3]))
    with open(prefix + ".ipa.tsv", "w") as f:
        f.write("function\tentries\tpushes\tsaved\town_write\tclobber\tneed\troot\tcut_keeps\tcut_drops\n")
        for k in range(nf):
            if entries[k]:
                f.write("%s\t%d\t%d\t%s\t%s\t%s\t%s\t%d\t%s\t%s\n" % (
                    fn_name[k], entries[k], push_dyn[k], names(saved[k]), names(own_write[k]), names(clobber[k]),
                    names(need[k]), int(root[k]), names(kept_entry[k]), names(dropped_entry[k])))
