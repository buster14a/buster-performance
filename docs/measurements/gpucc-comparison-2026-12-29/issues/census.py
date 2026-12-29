# census.py OBJ...: static counts in x86-64 objects, from objdump. Within a basic block (cut at labels that a jump names, jumps and calls):
#  loads: plain loads (mov*, not lea) from memory that isn't based on rsp/rbp; again: the same address text and width loaded before in the block with no store, call or write to its registers between
#  constidx: a memory operand whose index register holds a constant put there by a mov $imm in the same block
import re, subprocess, sys, collections
C = collections.Counter(); ex = {}
MEM = re.compile(r"(-?0x[0-9a-f]+|-?\d+)?\((%\w+)?(?:,(%\w+),(\d))?\)")
def full(r):
    r = r.lstrip("%"); m = re.match(r"r(\d+)[dwb]?$", r)
    if m: return "r" + m.group(1)
    r = re.sub(r"^[er]", "", r); return {"al": "ax", "ah": "ax", "bl": "bx", "bh": "bx", "cl": "cx", "ch": "cx", "dl": "dx", "dh": "dx", "sil": "si", "dil": "di", "bpl": "bp", "spl": "sp"}.get(r, r)
for o in sys.argv[1:]:
    txt = subprocess.run(["objdump", "-d", "--no-show-raw-insn", o], capture_output=True, text=True).stdout.split("\n")
    tgt = set(re.findall(r"^\s+[0-9a-f]+:\tj\w+\s+([0-9a-f]+)", "\n".join(txt), re.M)); seen, const, fn = {}, {}, ""
    for l in txt:
        if l.endswith(">:"): fn = l; seen, const = {}, {}; continue
        m = re.match(r"^\s+([0-9a-f]+):\t(\S+)\s*(.*)$", l)
        if not m: continue
        a, op, args = m.groups(); args = args.split(" #")[0].split(" <")[0].strip(); C["insns"] += 1
        if a in tgt: seen, const = {}, {}
        if op[0] == "j" or op.startswith(("call", "ret", "syscall", "rep", "lock", "xchg", "cmpxchg")): seen, const = {}, {}; continue
        parts = re.split(r",(?![^(]*\))", args); dst = parts[-1] if parts else ""
        mem = [p for p in parts if "(" in p]
        for p in mem:
            q = MEM.search(p)
            if q and q.group(3) and full(q.group(3)) in const and not op.startswith("lea"): C["constidx"] += 1; ex.setdefault("constidx", (o.split("/")[-1], fn, l.strip()))
            if q and q.group(3) and full(q.group(3)) in const and op.startswith("lea"): C["constidx_lea"] += 1
        load = op.startswith(("mov", "movz", "movs")) and len(parts) == 2 and "(" in parts[0] and dst.startswith("%") and not op.startswith("movabs")
        store = "(" in dst and not op.startswith(("cmp", "test", "lea", "push", "prefetch", "nop", "bt"))
        w = [] if ("(" in dst or op.startswith(("cmp", "test", "push", "nop", "ucomi", "comi"))) else [full(dst)]
        if op.startswith(("div", "idiv", "mul", "cqto", "cltd", "cwtl", "cltq")) or (op.startswith("imul") and len(parts) == 1): w += ["ax", "dx"]
        if load:
            q = MEM.search(parts[0]); base = q.group(2) if q else None
            if q and base and full(base) not in ("sp", "bp") and "%rip" not in parts[0]:
                C["loads"] += 1; k = (op, parts[0]); ci = q.group(3) and full(q.group(3)) in const
                if ci: k = (op, f"{int(q.group(1) or '0', 0) + int(const[full(q.group(3))][1:], 0) * int(q.group(4))}({q.group(2)})")
                elif not q.group(3): k = (op, f"{int(q.group(1) or '0', 0)}({q.group(2)})")
                if k in seen: C["again"] += 1; ex.setdefault("again", (o.split("/")[-1], fn, l.strip()))
                regs = {full(x) for x in (q.group(2), None if ci else q.group(3)) if x}
                for d in w:
                    seen = {x: r for x, r in seen.items() if d not in r}; const.pop(d, None)
                if not regs & set(w): seen[k] = regs
                continue
        if store: seen = {}
        for d in w:
            seen = {x: r for x, r in seen.items() if d not in r}; const.pop(d, None)
        if op.startswith("mov") and len(parts) == 2 and parts[0].startswith("$") and dst.startswith("%"): const[full(dst)] = parts[0]
print(f"insns {C['insns']:8} loads {C['loads']:7} again {C['again']:6} ({100*C['again']/max(1,C['loads']):.1f}%) constant index {C['constidx']:6} + lea {C['constidx_lea']}", ex.get("constidx", ("",))[:3] if len(sys.argv) > 2 else "")
