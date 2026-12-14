#!/usr/bin/env python3
import glob, os

HOME = os.path.expanduser("~")
SRC = os.path.join(HOME, "buster-fast-bench", "4273-antigravity", "lists", "wave6")
D = os.path.join(HOME, "buster-fast-bench", "4273-speed-antigravity")
AB_DIR = os.path.join(D, "lists", "ab")
PEER_DIR = os.path.join(D, "lists", "peers")
BIN = os.path.join(D, "bin")

def rewrite_out(cols, out_path):
    res = [c.replace("/dev/shm/4273-antigravity/", "/dev/shm/4273-speed/") for c in cols]
    i = 4
    while i < len(res):
        if res[i] == "-o" and i + 1 < len(res):
            res[i + 1] = out_path
            i += 2
        elif res[i].startswith("-o") and len(res[i]) > 2:
            res[i] = f"-o{out_path}"
            i += 1
        else:
            i += 1
    return res

for src in sorted(glob.glob(os.path.join(SRC, "*.list"))):
    bn = os.path.basename(src)
    wl = bn.split(".")[0]
    mode = bn.split(".")[1]
    is_1t = (mode == "1t")
    suf = "_1t" if is_1t else ""
    out_shm = f"/dev/shm/4273-speed/{wl}/link{suf}.out"
    rows = {}
    with open(src) as f:
        for line in f:
            cols = line.rstrip("\n").split("\t")
            if cols and cols[0]:
                rows[cols[0]] = cols
    comp_key = f"base{suf}"
    ld_key = f"buster_ld{suf}"
    ab_rows = []
    for label, bin_name, tmpl in [
        (f"base_comp{suf}", "compiler-base", rows[comp_key]),
        (f"base_ld{suf}",   "buster-ld-base", rows[ld_key]),
        (f"cur_comp{suf}",  "compiler-cur", rows[comp_key]),
        (f"cur_ld{suf}",    "buster-ld-cur", rows[ld_key]),
    ]:
        c = list(tmpl)
        c[0] = label
        c[3] = os.path.join(BIN, bin_name)
        ab_rows.append(rewrite_out(c, out_shm))
    with open(os.path.join(AB_DIR, bn), "w") as out:
        for c in ab_rows:
            out.write("\t".join(c) + "\n")

    peer_rows = []
    for k in [f"bald{suf}", f"wild{suf}", f"mold{suf}", f"lld{suf}"]:
        if k in rows:
            c = rewrite_out(rows[k], out_shm)
            peer_rows.append(c)
    c_cur = list(rows[ld_key])
    c_cur[0] = f"buster{suf}"
    c_cur[3] = os.path.join(BIN, "buster-ld-cur")
    peer_rows.append(rewrite_out(c_cur, out_shm))
    with open(os.path.join(PEER_DIR, bn), "w") as out:
        for c in peer_rows:
            out.write("\t".join(c) + "\n")
print("Generated AB and PEER lists cleanly.")
