# rot2.py OBJ...: rotations written as two shifts of a value that was loaded twice. Per block: a register's value is (load key) or (shift, count, load key); an or/xor/add of shl and shr of one key with counts that add up to the width is one.
import re, subprocess, sys, collections
sys.argv, objs = sys.argv[:1], sys.argv[1:]
src = open(__file__.replace("rot2", "census")).read().split("for o in sys.argv")[0]; exec(src)
n = collections.Counter(); r = 0
for o in objs:
    txt = subprocess.run(["objdump", "-d", "--no-show-raw-insn", o], capture_output=True, text=True).stdout.split("\n")
    tgt = set(re.findall(r"^\s+[0-9a-f]+:\tj\w+\s+([0-9a-f]+)", "\n".join(txt), re.M)); v, c, st, fn = {}, {}, 0, ""
    for l in txt:
        if l.endswith(">:"): fn = l.split("<")[1][:-2]; v, c = {}, {}; continue
        m = re.match(r"^\s+([0-9a-f]+):\t(\S+)\s*(.*)$", l)
        if not m: continue
        a, op, args = m.groups(); args = args.split(" #")[0].split(" <")[0].strip()
        if a in tgt: v, c = {}, {}
        if op[0] == "j" or op.startswith(("call", "ret", "lock", "xchg", "rep")): v, c = {}, {}; continue
        if op.startswith(("ror", "rol")): r += 1
        p = re.split(r",(?![^(]*\))", args); d = p[-1]
        if "(" in d and not op.startswith(("cmp", "test", "lea")): st += 1; continue
        if not d.startswith("%") or op.startswith(("cmp", "test")): continue
        D = full(d); w = 64 if re.match(r"%r(\d+$|[a-ds][xip]$|bp|sp)", d) else 32; new = None; newc = None
        if op.startswith("mov") and p[0].startswith("$"): newc = int(p[0][1:], 0)
        elif op.startswith("mov") and "(" in p[0]:
            q = MEM.search(p[0]); disp = int(q.group(1) or "0", 0) if q else 0; ix = q and q.group(3)
            if ix and full(ix) in c: disp += c[full(ix)] * int(q.group(4)); ix = None
            new = ("load", st, disp, q and q.group(2), id(v.get("gen", 0)) and v.get(("w", full(q.group(2) or "x")), 0), ix, v.get(("w", full(ix)), 0) if ix else 0, w)
        elif op.startswith("mov") and p[0].startswith("%"): new = v.get(full(p[0])); newc = c.get(full(p[0]))
        elif op.startswith(("shr", "shl")) and p[0].startswith("$") and v.get(D, ("",))[0] == "load": new = (op[:3], int(p[0][1:], 0), v[D], w)
        elif op.startswith(("or", "xor", "add")) and p[0].startswith("%"):
            x, y = v.get(D), v.get(full(p[0]))
            if x and y and {x[0], y[0]} == {"shr", "shl"} and x[2] == y[2] and x[1] + y[1] == x[3]: n[fn] += 1
        v[("w", D)] = v.get(("w", D), 0) + 1; v.pop(D, None); c.pop(D, None)
        if new: v[D] = new
        if newc is not None: c[D] = newc
print(sum(n.values()), "loaded twice;", r, "ror/rol;", n.most_common(6))
