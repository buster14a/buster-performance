#!/usr/bin/env python3
# buster#5683 part 1: dynamic ceiling of Forge's fastpath split from callgrind --dump-instr=yes profiles.
#
# For each function f of the program's own executable (objdump -d, Intel syntax):
#   frame ops   push/pop of any register, mov rbp,rsp, sub/add rsp,imm, lea rsp,[...], leave, and Wavefront -O0's
#               callee-saved restores (mov rbx|r12..r15, QWORD PTR [rbp-N] in the run just before a leave).
#               ret is not one: the kept half keeps it.
#   E_f         invocations that ran the frame setup: the most executions of any frame push (or of the first
#               frame op when the function pushes nothing).
#   F_f         executed frame ops / E_f (frame ops one such invocation runs).
#   C_f         executed call instructions in f.
#   lower       max(0, E_f - C_f) * F_f: at least E_f - C_f of those invocations made no call.
#   keep_rbp    the same with push rbp, mov rbp,rsp, leave and pop rbp left in the kept half (#5520's rule read
#               strictly: %rbp frames stay until .eh_frame), so only callee-saved saves/restores and rsp moves go.
#   cost rule   Forge's rule on machine code (split_cost): lower_pass* keep only functions whose split costs <= N.
#   upper       every executed frame op of f when f has a static path from its entry to a ret or a tail jmp
#               out of f that passes no call (an indirect jmp counts as such an exit).
# Functions with a call instruction are the split's population; functions without one (leaves) are reported apart.
# usage: analyze_dyn.py EXECUTABLE PROFILE.cg [--top N]
import re
import subprocess
import sys

CSR = {"rbx", "rbp", "r12", "r13", "r14", "r15"}
RESTORE = re.compile(r"^mov\s+(rbx|r12|r13|r14|r15),QWORD PTR \[rbp-0x[0-9a-f]+\]$")


def disassemble(exe):
    out = subprocess.run(["objdump", "-d", "--no-show-raw-insn", "-M", "intel", "--section=.text", exe],
                         check=True, capture_output=True, text=True).stdout
    funcs = []
    cur = None
    for line in out.splitlines():
        m = re.match(r"^([0-9a-f]+) <(.+)>:$", line)
        if m:
            cur = {"name": m.group(2), "start": int(m.group(1), 16), "ins": []}
            funcs.append(cur)
            continue
        m = re.match(r"^\s+([0-9a-f]+):\s+(.*)$", line)
        if m and cur is not None:
            text = re.sub(r"\s+#.*$", "", m.group(2)).strip()
            text = re.sub(r"^(rex(\.\w+)?|data16|cs nop|ds|notrack|bnd)\s+", "", text)
            cur["ins"].append((int(m.group(1), 16), text))
    return funcs


def mnem(text):
    return text.split(None, 1)[0] if text else ""


def operands(text):
    parts = text.split(None, 1)
    return parts[1] if len(parts) > 1 else ""


def classify(f):
    ins = f["ins"]
    frame = set()
    pushes = []
    for i, (a, t) in enumerate(ins):
        m = mnem(t)
        o = operands(t)
        if m in ("push", "pop") and re.match(r"^r\w+$", o):
            frame.add(a)
            if m == "push":
                pushes.append(a)
        elif t == "mov rbp,rsp" or m == "leave":
            frame.add(a)
        elif m in ("sub", "add") and re.match(r"^rsp,0x[0-9a-f]+$", o):
            frame.add(a)
        elif m == "lea" and o.startswith("rsp,"):
            frame.add(a)
        if m == "leave":
            j = i - 1
            while j >= 0 and RESTORE.match(ins[j][1]):
                frame.add(ins[j][0])
                j -= 1
    return frame, pushes


def is_call(t):
    return mnem(t) == "call"


def call_free_path(f, lo, hi):
    ins = f["ins"]
    idx = {a: i for i, (a, t) in enumerate(ins)}
    seen = [False] * len(ins)
    stack = [0] if ins else []
    found = False
    while stack and not found:
        i = stack.pop()
        if seen[i]:
            continue
        seen[i] = True
        a, t = ins[i]
        m = mnem(t)
        if is_call(t):
            continue
        if m == "ret":
            found = True
            break
        if m in ("ud2", "hlt", "int3"):
            continue
        if m == "jmp" or (m.startswith("j") and m != "jmp"):
            o = operands(t)
            tm = re.match(r"^([0-9a-f]+)\s*<", o)
            if tm is None:
                if m == "jmp":
                    found = True  # indirect jmp: counted as an exit (upper bound)
                    break
            else:
                tgt = int(tm.group(1), 16)
                if tgt < lo or tgt >= hi:
                    found = True  # tail jmp out of f
                    break
                if tgt in idx:
                    stack.append(idx[tgt])
            if m == "jmp":
                continue
        if i + 1 < len(ins):
            stack.append(i + 1)
    return found


def split_cost(f, lo, hi, frame):
    # Forge's cost rule on machine code: kept half K = instructions on paths from the entry to an exit (ret, tail
    # jmp out of f) that pass no call, no indirect jmp and no address of a stack slot (lea of rsp/rbp, not into rsp);
    # entered = successors of K outside K; shared = K instructions reachable from those, frame ops not counted.
    ins = f["ins"]
    n = len(ins)
    idx = {a: i for i, (a, t) in enumerate(ins)}
    succ = [[] for _ in range(n)]
    exit_ = [False] * n
    blocked = [False] * n
    for i, (a, t) in enumerate(ins):
        m = mnem(t)
        o = operands(t)
        if is_call(t) or (m == "lea" and not o.startswith("rsp,") and re.search(r"\[(rsp|rbp)", o)):
            blocked[i] = True
        if m == "ret":
            exit_[i] = True
            continue
        if m in ("ud2", "hlt", "int3"):
            continue
        if m.startswith("j"):
            tm = re.match(r"^([0-9a-f]+)\s*<", o)
            if tm is None:
                if m == "jmp":
                    blocked[i] = True  # jump table or computed goto: targets unknown, the kept half stops here
                    continue
            else:
                tgt = int(tm.group(1), 16)
                if tgt < lo or tgt >= hi:
                    if m == "jmp":
                        exit_[i] = True
                        continue
                elif tgt in idx:
                    succ[i].append(idx[tgt])
            if m == "jmp":
                continue
        if i + 1 < n:
            succ[i].append(i + 1)
    pred = [[] for _ in range(n)]
    for i in range(n):
        for j in succ[i]:
            pred[j].append(i)
    inr = [False] * n
    stack = [i for i in range(n) if exit_[i] and not blocked[i]]
    for i in stack:
        inr[i] = True
    while stack:
        j = stack.pop()
        for i in pred[j]:
            if not inr[i] and not blocked[i]:
                inr[i] = True
                stack.append(i)
    if n == 0 or not inr[0]:
        return False, -1, 0
    ink = [False] * n
    ink[0] = True
    stack = [0]
    while stack:
        i = stack.pop()
        for j in succ[i]:
            if inr[j] and not ink[j]:
                ink[j] = True
                stack.append(j)
    entered = sorted({j for i in range(n) if ink[i] for j in succ[i] if not ink[j]})
    reach = [False] * n
    stack = list(entered)
    for j in stack:
        reach[j] = True
    while stack:
        i = stack.pop()
        for j in succ[i]:
            if not reach[j]:
                reach[j] = True
                stack.append(j)
    shared = sum(1 for i in range(n) if ink[i] and reach[i] and ins[i][0] not in frame)
    return True, shared + 3 * len(entered), len(entered)


def parse_cg(path, exe):
    counts = {}
    total = 0
    obj_names = {}
    in_main = False
    pos = 0
    skip_next = False
    for line in open(path):
        line = line.rstrip("\n")
        if line.startswith("summary:"):
            total = int(line.split()[1])
            continue
        if line.startswith("ob="):
            m = re.match(r"^ob=\((\d+)\)\s*(.*)$", line)
            if m:
                if m.group(2):
                    obj_names[m.group(1)] = m.group(2)
                in_main = obj_names.get(m.group(1)) == exe
            continue
        if line.startswith("cob="):
            m = re.match(r"^cob=\((\d+)\)\s*(.*)$", line)
            if m and m.group(2):
                obj_names[m.group(1)] = m.group(2)
            continue
        if line.startswith("calls="):
            skip_next = True
            continue
        if not line or not (line[0] in "+-*" or line.startswith("0x")):
            continue
        parts = line.split()
        p = parts[0]
        if p == "*":
            pass
        elif p[0] == "+":
            pos += int(p[1:], 16) if p[1:].startswith("0x") else int(p[1:])
        elif p[0] == "-":
            pos -= int(p[1:], 16) if p[1:].startswith("0x") else int(p[1:])
        else:
            pos = int(p, 16)
        if skip_next:
            skip_next = False
            continue
        if in_main and len(parts) >= 3:
            counts[pos] = counts.get(pos, 0) + int(parts[2])
    return counts, total


def main():
    exe = sys.argv[1]
    prof = sys.argv[2]
    top = int(sys.argv[sys.argv.index("--top") + 1]) if "--top" in sys.argv else 10
    funcs = disassemble(exe)
    counts, total = parse_cg(prof, exe)
    own = sum(counts.values())
    rows = []
    agg = {"lower": 0, "upper": 0, "frame_all": 0, "frame_callers": 0, "frame_leaves": 0, "lower_pass": 0, "lower_pass32": 0, "lower_pass128": 0, "lower_cand": 0, "lower_keep_rbp": 0, "lower_keep_rbp_pass": 0}
    for k, f in enumerate(funcs):
        lo = f["start"]
        hi = funcs[k + 1]["start"] if k + 1 < len(funcs) else (f["ins"][-1][0] + 16 if f["ins"] else lo)
        frame, pushes = classify(f)
        fexec = sum(counts.get(a, 0) for a in frame)
        if fexec == 0:
            continue
        has_call = any(is_call(t) for a, t in f["ins"])
        agg["frame_all"] += fexec
        if not has_call:
            agg["frame_leaves"] += fexec
            continue
        agg["frame_callers"] += fexec
        if pushes:
            e = max(counts.get(a, 0) for a in pushes)
        else:
            e = max(counts.get(a, 0) for a in frame)
        c = sum(counts.get(a, 0) for a, t in f["ins"] if is_call(t))
        fper = fexec / e if e else 0.0
        lower = max(0, e - c) * fper
        cfp = call_free_path(f, lo, hi)
        upper = fexec if cfp else 0
        rbp_ops = {a for a, t in f["ins"] if a in frame and t in ("push rbp", "pop rbp", "mov rbp,rsp", "leave")}
        rexec = sum(counts.get(a, 0) for a in rbp_ops)
        lower_keep_rbp = max(0, e - c) * ((fexec - rexec) / e if e else 0.0)
        cand, cost, nent = split_cost(f, lo, hi, frame)
        passes = cand and cost <= 8
        agg["lower"] += lower
        agg["upper"] += upper
        agg["lower_keep_rbp"] += lower_keep_rbp
        if passes:
            agg["lower_pass"] += lower
            agg["lower_keep_rbp_pass"] += lower_keep_rbp
        if cand and cost <= 32:
            agg["lower_pass32"] += lower
        if cand and cost <= 128:
            agg["lower_pass128"] += lower
        if cand:
            agg["lower_cand"] += lower
        inv = counts.get(f["ins"][0][0], 0) if f["ins"] else 0
        rows.append((lower, f["name"], inv, e, c, fper, upper, cfp, cost, "PASS" if passes else ("over" if cand else "none")))
    print("profile\t%s" % prof)
    print("total_Ir\t%d" % total)
    print("own_Ir\t%d" % own)
    for key in ("frame_all", "frame_leaves", "frame_callers", "upper", "lower", "lower_cand", "lower_pass128", "lower_pass32", "lower_pass", "lower_keep_rbp", "lower_keep_rbp_pass"):
        print("%s\t%.0f\t%.3f%%\t%.3f%% of own" % (key, agg[key], 100.0 * agg[key] / total, 100.0 * agg[key] / own))
    rows.sort(reverse=True)
    print("top\tlower\tfunction\tI\tE\tC\tF\tupper\tcall_free_path\tmachine_cost\tcost_rule")
    for r in rows[:top]:
        print("top\t%.0f\t%s\t%d\t%d\t%d\t%.2f\t%d\t%s\t%d\t%s" % r)
    if "--all" in sys.argv:
        for r in rows:
            if r[0] > 0:
                print("row\t%.0f\t%s\t%d\t%d\t%d\t%.2f\t%d\t%s\t%d\t%s" % r)


main()
