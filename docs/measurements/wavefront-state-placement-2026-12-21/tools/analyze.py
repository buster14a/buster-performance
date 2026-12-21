#!/usr/bin/env python3
# analyze.py TABLE.tab TABLE.txt OUT.bin [PREFIX]: totals and per-function tables of step.c's census.
import collections
import struct
import sys

import numpy as np

tab, txt, binf = sys.argv[1], sys.argv[2], sys.argv[3]
prefix = sys.argv[4] if len(sys.argv) > 4 else None

F_COND, F_CALL, F_RET, F_IJMP, F_PUSH, F_POP, F_WFLAGS, F_RFLAGS, F_LOAD, F_STORE, F_UNDEC, F_JMP, F_ICALL, F_VSIB, F_FUNC, F_PUREMOV = [1 << i for i in range(16)]
CLS = ["stack", "engine", "rodata", "image_rw", "other", "unknown"]

ins_dt = np.dtype([("addr", "<u8"), ("len", "<u4"), ("flags", "<u4"), ("base", "u1"), ("index", "u1"), ("scale", "u1"), ("size", "u1"), ("rmask", "<u2"), ("wmask", "<u2"),
                   ("disp", "<i8"), ("target", "<u8"), ("func", "<u4"), ("lat", "<u4")])
stat_dt = np.dtype([("count", "<u8"), ("taken", "<u8"), ("mis", "<u8"), ("crit", "<u8", 3), ("fed_exec", "<u8", 3), ("mis_fed", "<u8", 6), ("exec_fed", "<u8", 6), ("cls", "<u8", 6),
                    ("ea_first", "<u8"), ("ea_varies", "<u4"), ("pad", "<u4"), ("fwd", "<u8", 3), ("carried", "<u8"), ("carried_age", "<u8"), ("removed", "<u8"), ("lat_gain", "<f8", 2)])

def load(tab, txt, binf):
    with open(tab, "rb") as f:
        n = struct.unpack("<Q", f.read(8))[0]
        ins = np.frombuffer(f.read(), dtype=ins_dt, count=n)
    funcs = []
    texts = []
    with open(txt) as f:
        for line in f:
            a, ln, fl, fn, t = line.rstrip("\n").split("\t")
            funcs.append(fn)
            texts.append(t)
    with open(binf, "rb") as f:
        header = struct.unpack("<8Q", f.read(64))
        st = np.frombuffer(f.read(header[0] * stat_dt.itemsize), dtype=stat_dt, count=header[0])
        eng_size = header[2]
        eng_ld = np.frombuffer(f.read(eng_size * 4), dtype="<u4")
        eng_st = np.frombuffer(f.read(eng_size * 4), dtype="<u4")
        age = np.frombuffer(f.read(6 * 6 * 8), dtype="<u8").reshape(6, 6)
        age_all = np.frombuffer(f.read(6 * 6 * 8), dtype="<u8").reshape(6, 6)
        global model
        model = np.frombuffer(f.read(16 * 8), dtype="<f8")
    return ins, funcs, texts, header, st, eng_ld, eng_st, age, age_all

if __name__ == "__main__":
    ins, funcs, texts, header, st, eng_ld, eng_st, age, age_all = load(tab, txt, binf)
    fl = ins["flags"]
    cnt = st["count"]
    is_load = (fl & (F_LOAD | F_POP | F_RET)) != 0
    is_store = (fl & (F_STORE | F_PUSH | F_CALL)) != 0
    print("instructions", int(cnt.sum()), "steps", header[3])
    print("loads", int(cnt[is_load].sum()), "stores", int(cnt[is_store].sum()))
    for c, name in enumerate(CLS):
        print("  %-9s loads %10d stores %10d" % (name, int(st["cls"][is_load, c].sum()), int(st["cls"][is_store, c].sum())))
    push = (fl & F_PUSH) != 0
    pop = (fl & F_POP) != 0
    call = (fl & F_CALL) != 0
    print("calls", int(cnt[call].sum()), "pushes", int(cnt[push].sum()), "pops", int(cnt[pop].sum()), "rets", int(cnt[(fl & F_RET) != 0].sum()))
    cond = (fl & F_COND) != 0
    ind = (fl & (F_IJMP | F_ICALL)) != 0
    print("cond", int(cnt[cond].sum()), "mis", int(st["mis"][cond].sum()), "indirect", int(cnt[ind].sum()), "mis", int(st["mis"][ind].sum()))
    print("mispredicts whose nearest feeding load within 16 instructions is of class:")
    br = cond | ind
    for c, name in enumerate(CLS):
        print("  %-9s mis %9d  exec %10d" % (name, int(st["mis_fed"][br, c].sum()), int(st["exec_fed"][br, c].sum())))
    print("age of nearest feeding load at mispredicts (<=2, <=4, <=8, <=16, <=32, more), by class:")
    for c, name in enumerate(CLS):
        print("  %-9s" % name, " ".join("%8d" % int(x) for x in age[c]))
    m = model
    mis_total = int(st["mis"].sum())
    print("model, forwarding 6 cycles: real %.3f M, counterfactual %.3f M; forwarding 1 cycle: real %.3f M, counterfactual %.3f M (cycles before a fixed penalty a mispredict)" % (m[0] / 1e6, m[1] / 1e6, m[2] / 1e6, m[3] / 1e6))
    print("  tails (resolve minus dispatch, summed over %d mispredicts): %.3f %.3f %.3f %.3f M; per mispredict %.2f %.2f %.2f %.2f" % ((mis_total,) + tuple(m[4:8] / 1e6) + tuple(m[4:8] / max(mis_total, 1))))
    print("  kept instructions %d of %d; removed stack %d engine %d; unattributed latency gain %.0f %.0f" % (m[10], int(cnt.sum()), m[11], m[12], m[8], m[9]))
    print("  slot gain at width %.1f: %.3f M cycles; latency gain: %.3f M (forward 6), %.3f M (forward 1)" % (m[13], (cnt.sum() - m[10]) / m[13] / 1e6, (m[4] - m[5]) / 1e6, (m[6] - m[7]) / 1e6))
    # per function
    per = collections.defaultdict(lambda: np.zeros(12, dtype=np.int64))
    fidx = ins["func"]
    order = np.argsort(fidx, kind="stable")
    names = sorted(set(funcs))
    fn_of = np.array(funcs)
    import pandas as pd
    df = pd.DataFrame({
        "fn": fn_of,
        "insn": cnt,
        "stack_ld": np.where(is_load, st["cls"][:, 0], 0),
        "stack_st": np.where(is_store, st["cls"][:, 0], 0),
        "eng_ld": np.where(is_load, st["cls"][:, 1], 0),
        "eng_st": np.where(is_store, st["cls"][:, 1], 0),
        "ro_ld": np.where(is_load, st["cls"][:, 2], 0),
        "oth_ld": np.where(is_load, st["cls"][:, 4], 0),
        "oth_st": np.where(is_store, st["cls"][:, 4], 0),
        "push": np.where(push, cnt, 0),
        "entries": np.where((fl & F_FUNC) != 0, cnt, 0),
        "mis": st["mis"],
        "mis_fed_stack": np.where(br, st["mis_fed"][:, 0], 0),
        "mis_fed_eng": np.where(br, st["mis_fed"][:, 1], 0),
        "removed": st["removed"],
        "lat6": st["lat_gain"][:, 0].round(0),
        "lat1": st["lat_gain"][:, 1].round(0),
    })
    g = df.groupby("fn").sum().sort_values("insn", ascending=False)
    pd.set_option("display.width", 250)
    pd.set_option("display.max_rows", 200)
    print(g.head(45).to_string())
    if prefix:
        g.to_csv(prefix + ".functions.tsv", sep="\t")
