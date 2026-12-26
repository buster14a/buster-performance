"""How many executed calls stand in tail position: tail_census.py EXE CALLGRIND_OUT

EXE isn't stripped. CALLGRIND_OUT comes from valgrind --tool=callgrind --dump-instr=yes --compress-pos=no --compress-strings=no.
A call is in tail position if nothing but moves of its result, frame teardown and the return follow it. Whether a local's
address escaped isn't checked, so the count is an upper bound.
"""
import collections, re, subprocess, sys
exe, out = sys.argv[1:3]
cost = collections.Counter()
for l in open(out):
    m = re.match(r"0x([0-9a-f]+) \d+ (\d+)$", l)
    if m:
        cost[int(m[1], 16)] += int(m[2])
    elif l.startswith("calls="):
        skip = True
        continue
# A line behind calls= is the callee's inclusive cost at the call's own address: read again without those.
cost.clear()
skip = False
for l in open(out):
    if l.startswith("calls="):
        skip = True
        continue
    m = re.match(r"0x([0-9a-f]+) \d+ (\d+)$", l)
    if m:
        if not skip:
            cost[int(m[1], 16)] += int(m[2])
        skip = False
text = subprocess.run(["llvm-objdump", "-d", "--no-show-raw-insn", exe], capture_output=True, text=True).stdout
fn, code, funcs = None, [], {}
for l in text.splitlines():
    m = re.match(r"([0-9a-f]+) <(.+)>:$", l)
    if m:
        fn = m[2]
        funcs[fn] = []
        continue
    m = re.match(r"\s*([0-9a-f]+):\s+(\S+)\s*(.*)$", l)
    if m and fn:
        funcs[fn].append((int(m[1], 16), m[2], m[3]))
total = sum(cost.values())
calls = tails = selfs = 0
stat = [0, 0, 0]
by = collections.Counter()
for fn, ins in funcs.items():
    for i, (a, op, arg) in enumerate(ins):
        if not op.startswith("call"):
            continue
        stat[0] += 1
        n = cost[a]
        calls += n
        ok = False
        for b, o, x in ins[i + 1:i + 14]:
            if o.startswith("ret"):
                ok = True
                break
            if o in ("leave", "leaveq") or o.startswith("pop") or (o.startswith("add") and "rsp" in x) or (o.startswith("mov") and re.search(r"\(%rbp\), %r(bx|1[2-5])$", x)) or re.match(r"mov\w*$", o) and x in ("%rax, %rax", "%eax, %eax"):
                continue
            break
        if ok:
            stat[1] += 1
            tails += n
            m = re.search(r"<([^>+]+)>", arg)
            if m and m[1] == fn:
                stat[2] += 1
                selfs += n
            by[(fn, m[1] if m else "indirect")] += n
print(f"{total/1e6:.1f} M instructions; calls {calls/1e6:.2f} M; in tail position {tails/1e6:.3f} M ({100*tails/max(calls,1):.1f}% of calls, {100*tails/total:.2f} per 100 instructions), of them to the function itself {selfs/1e6:.3f} M")
print(f"static: {stat[0]} calls, {stat[1]} in tail position, {stat[2]} to the function itself")
for (f, t), n in by.most_common(8):
    print(f"  {n:>9} {f} -> {t}")
