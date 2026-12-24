#!/usr/bin/env python3
import collections, os, re, subprocess

WORK = os.path.expanduser("~/buster-fast-bench/5687-ag")
BIN = os.path.join(WORK, "buster/build/buster-wf-cc")
DIR = os.path.join(WORK, "baseline_unthrottled")
OUT = os.path.join(DIR, "mop_count_analysis.txt")

# 1. Get exact address of static WfEngine `eng` (offset 0 = mop_count)
nm_out = subprocess.check_output(["nm", BIN], text=True)
mop_addr = None
for line in nm_out.splitlines():
    parts = line.split()
    if len(parts) == 3 and parts[2] == "eng":
        mop_addr = int(parts[0], 16)
        break
assert mop_addr is not None, "symbol 'eng' not found"
hex_exact = f"{mop_addr:x}"

# 2. Disassemble binary and find every instruction accessing eng->mop_count
obj = subprocess.check_output(["objdump", "-d", "-M", "intel", BIN], text=True)
cur_fn = "?"
addr_to_fn = {}
addr_to_asm = {}
mop_insns = {}  # addr -> (fn, kind, txt)

fn_re = re.compile(r"^[0-9a-f]+ <([^>]+)>:")
ins_re = re.compile(r"^\s*([0-9a-f]+):\s+(?:[0-9a-f]{2}\s+)+\s*(.*)$")
comment_re = re.compile(r"#\s*(?:0x)?([0-9a-f]+)\b")

for line in obj.splitlines():
    m = fn_re.match(line)
    if m:
        cur_fn = m.group(1)
        continue
    m = ins_re.match(line)
    if not m:
        continue
    a = int(m.group(1), 16)
    txt = m.group(2).strip()
    addr_to_fn[a] = cur_fn
    addr_to_asm[a] = txt
    mnem = txt.split()[0] if txt else ""
    if mnem in ("lea", "nop", "jmp", "call"):
        continue
    hit = False
    mc = comment_re.search(txt)
    if mc and int(mc.group(1), 16) == mop_addr and "[" in txt:
        hit = True
    elif f"[0x{hex_exact}]" in txt or f"[{hex_exact}]" in txt:
        hit = True
    if hit:
        body = txt.split("#")[0]
        if mnem in ("inc", "dec", "add", "sub", "xadd") and "[" in body.split(",")[0]:
            kind = "rmw"
        elif "," in body and "[" in body.split(",")[0]:
            if mnem in ("cmp", "test"):
                kind = "load"
            else:
                kind = "store"
        else:
            kind = "load"
        mop_insns[a] = (cur_fn, kind, txt)

def load_perf(fname):
    p = os.path.join(DIR, fname)
    out = subprocess.check_output(["perf", "script", "-i", p, "-F", "ip,period"], text=True)
    ip_per = collections.Counter()
    for line in out.splitlines():
        parts = line.split()
        if len(parts) < 2:
            continue
        try:
            per = int(parts[0])
            ip = int(parts[1], 16)
        except ValueError:
            continue
        ip_per[ip] += per
    return ip_per

sq_cyc = load_perf("cycles.perf.data")
sq_ins = load_perf("insns.perf.data")
sq_stlf = load_perf("stlf.perf.data")
sq_ibs = load_perf("ibs.perf.data")

fn_stats = collections.defaultdict(lambda: [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0])
# [ld_ins, st_ins, rmw_ins, cyc, stlf, ibs, sites]
tot = [0.0] * 6
detail = []

for a, (fn, kind, txt) in mop_insns.items():
    c = sq_cyc[a] / 100.0
    i = sq_ins[a] / 100.0
    s = sq_stlf[a] / 100.0
    b = sq_ibs[a] / 100.0
    st = fn_stats[fn]
    if kind == "load":
        st[0] += i; tot[0] += i
    elif kind == "store":
        st[1] += i; tot[1] += i
    else:
        st[2] += i; tot[2] += i
    st[3] += c; st[4] += s; st[5] += b; st[6] += 1
    tot[3] += c; tot[4] += s; tot[5] += b
    if i + c + b > 0:
        detail.append((i + b, i, c, s, b, kind, fn, a, txt))

with open(OUT, "w") as f:
    P = lambda s="": f.write(s + "\n")
    P(f"=== eng->mop_count TRAFFIC ON CURRENT MAIN (b1cd517, sqlite3.c, per compile) ===")
    P(f"eng->mop_count = &eng = 0x{mop_addr:x} ({len(mop_insns)} static direct sites across binary)")
    P(f"TOTAL exact-IP: ld_ins={tot[0]:,.0f}  st_ins={tot[1]:,.0f}  rmw_ins={tot[2]:,.0f}  "
      f"(total_ops={tot[0]+tot[1]+tot[2]:,.0f})  cyc={tot[3]:,.0f}  stlf={tot[4]:,.0f}  ibs={tot[5]:,.0f}")
    P()
    P(f"  {'Function':36s} {'sites':>5s} {'ld_ins':>9s} {'st_ins':>9s} {'rmw_ins':>8s} {'cycles':>9s} {'stlf':>8s} {'ibs':>8s}")
    for fn, st in sorted(fn_stats.items(), key=lambda kv: -(kv[1][0]+kv[1][1]+kv[1][2]+kv[1][5]))[:30]:
        if st[0] + st[1] + st[2] + st[3] + st[5] == 0:
            continue
        P(f"  {fn:36s} {st[6]:5d} {st[0]:9,.0f} {st[1]:9,.0f} {st[2]:8,.0f} {st[3]:9,.0f} {st[4]:8,.0f} {st[5]:8,.0f}")
    P()
    P("  Top 25 eng->mop_count instructions (by insns + ibs):")
    for _, i, c, s, b, kind, fn, a, txt in sorted(detail, reverse=True)[:25]:
        P(f"    0x{a:x} [{kind:5s}] ins={i:8,.0f} cyc={c:7,.0f} stlf={s:6,.0f} ibs={b:7,.0f}  {fn:30s} | {txt}")

print(f"Wrote {OUT}")
