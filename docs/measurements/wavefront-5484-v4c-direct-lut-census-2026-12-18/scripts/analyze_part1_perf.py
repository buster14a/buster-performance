#!/usr/bin/env python3
"""Offline DWARF -gline-tables-only IP attribution for V4-C Part 1 (cycles, insns, L1D write-allocates, IBS ops)."""
import json, os, subprocess, sys

bin_path = sys.argv[1]
part1_dir = sys.argv[2]
out_dir = sys.argv[3]
os.makedirs(out_dir, exist_ok=True)

corpora = ["sqlite3", "shell", "lua33", "musl1336", "radbin", "lnk", "raddbg"]

# 1. Load perf stat baselines
stats = {c: {} for c in corpora}
for c in corpora:
    for ptag in ("p1", "p2", "p3"):
        p = os.path.join(part1_dir, "stat", f"{c}_{ptag}.json")
        if not os.path.exists(p):
            continue
        for line in open(p):
            line = line.strip()
            if not line:
                continue
            d = json.loads(line)
            ev = d.get("event", "")
            val = float(d.get("counter-value", 0.0))
            stats[c][ev] = val

# 2. Load all IP histograms across events
events = ["cyc", "ins", "rdx", "ibs1"]
ip_hists = {(c, ev): {} for c in corpora for ev in events}
all_ips = set()
for c in corpora:
    for ev in events:
        hp = os.path.join(part1_dir, "rec", f"{c}_{ev}_ip_hist.txt")
        if not os.path.exists(hp):
            continue
        h = {}
        for line in open(hp):
            parts = line.split()
            if len(parts) == 2:
                ip = parts[0]
                if not ip.startswith("0x"):
                    ip = "0x" + ip
                norm = hex(int(ip, 16))
                cnt = int(parts[1])
                h[norm] = h.get(norm, 0) + cnt
                all_ips.add(norm)
        ip_hists[(c, ev)] = h

# 3. Batch addr2line -a -f -i on all unique IPs
ip_list = sorted(all_ips)
ip_to_frames = {}
if ip_list:
    proc = subprocess.run(
        ["addr2line", "-a", "-f", "-i", "-e", bin_path],
        input="\n".join(ip_list) + "\n",
        text=True, capture_output=True, check=True,
    )
    cur_ip = None
    lines = proc.stdout.splitlines()
    i = 0
    while i < len(lines):
        ln = lines[i].strip()
        if ln.startswith("0x"):
            cur_ip = hex(int(ln, 16))
            ip_to_frames[cur_ip] = []
            i += 1
        elif cur_ip is not None and i + 1 < len(lines):
            ip_to_frames[cur_ip].append((ln, lines[i + 1].strip()))
            i += 2
        else:
            i += 1

# Also map every IP to its enclosing ELF symbol via nm -nS so we know wf_lower_function / wf_encode_flush / etc.
nm_out = subprocess.run(["nm", "-nS", bin_path], text=True, capture_output=True, check=True).stdout
syms = []
for line in nm_out.splitlines():
    p = line.split()
    if len(p) >= 4 and p[2] in ("t", "T"):
        addr = int(p[0], 16)
        sz = int(p[1], 16)
        if sz > 0:
            syms.append((addr, addr + sz, p[3]))
syms.sort()

import bisect
sym_starts = [s[0] for s in syms]
def ip_to_sym(ip_hex):
    a = int(ip_hex, 16)
    idx = bisect.bisect_right(sym_starts, a) - 1
    if idx >= 0 and syms[idx][0] <= a < syms[idx][1]:
        return syms[idx][2]
    return "unknown"

def parse_loc(loc):
    if ":" not in loc:
        return ("", -1)
    f, rest = loc.rsplit(":", 1)
    try:
        lno = int(rest.split()[0])
    except Exception:
        lno = -1
    return (os.path.basename(f), lno)

def classify(ip_hex, frames):
    sym = ip_to_sym(ip_hex)
    # Direct out-of-line encoder / patcher / raw functions first
    if sym == "wf_encode_flush":
        # Sub-classify inside wf_encode_flush
        for _, loc in frames:
            fn, lno = parse_loc(loc)
            if fn == "c_wavefront_encode.c":
                if 564 <= lno <= 578: return "enc_flush_pad"
                if 850 <= lno <= 888: return "enc_flush_labels"
                if 889 <= lno <= 913: return "enc_flush_patches"
                if 914 <= lno <= 969: return "enc_flush_relocs"
        return "enc_flush_vec"
    if sym == "wf_encode_flush_sib_cold":
        return "enc_flush_sib_cold"
    if sym == "wf_flush_and_patch_tile":
        for _, loc in frames:
            fn, lno = parse_loc(loc)
            if fn == "c_wavefront_encode.c":
                if 1188 <= lno <= 1194: return "tile_branch_patch"
                if 1195 <= lno <= 1212: return "tile_fn_data_fixup"
        return "tile_patch_other"
    if sym == "wf_emit_raw_cold" or sym == "wf_emit_raw_reloc_cold":
        return "mop_emit_raw_cold"
    if sym == "wf_flush_mops_cold":
        return "mop_maybe_flush"
    if sym == "wf_fold_local_text_relocs":
        return "fold_local_relocs"

    # Inline line-table classification inside FUNC_BODY / warm_be / cold lowering!
    for _, loc in frames:
        fn, lno = parse_loc(loc)
        if fn == "c_wavefront_base.h" and 749 <= lno <= 754:
            return "mop_pack_store_fb"
        if fn == "c_wavefront_encode.c":
            if 982 <= lno <= 998 or 1008 <= lno <= 1053:
                return "mop_pack_store_fb"
            if 1000 <= lno <= 1006:
                return "mop_maybe_flush"
        if fn == "c_wavefront_lower.c":
            if 3670 <= lno <= 3699:
                return "mop_pack_store_fb"
            if 18774 <= lno <= 18786 or 18912 <= lno <= 18922:
                return "mop_prolog_epilog_emit"
            if 18867 <= lno <= 18906:
                return "prolog_trim_5302"
            if 18156 <= lno <= 18160 or 18715 <= lno <= 18725:
                return "mop_maybe_flush"
            if (9379 <= lno <= 9383) or (9546 <= lno <= 9560) or (10306 <= lno <= 10313):
                return "retro_sc_patch"
            if lno in (5379, 6632, 6805):
                return "mop_maybe_flush"
        if fn == "c_wavefront_c17_cold.c" and lno in (41, 42, 43, 44, 45, 46, 47, 48, 4798, 5012):
            return "mop_maybe_flush" if lno in (46, 47, 48, 4798, 5012) else "mop_pack_store_fb"

    # Otherwise check whether it's in FUNC_BODY lowering vs other stages
    for _, loc in frames:
        fn, _ = parse_loc(loc)
        if fn in ("c_wavefront_lower.c", "c_wavefront_c17_cold.c"):
            return "func_body_other"
    return "other_stages"

buckets = [
    "mop_pack_store_fb",
    "mop_prolog_epilog_emit",
    "mop_emit_raw_cold",
    "mop_maybe_flush",
    "prolog_trim_5302",
    "retro_sc_patch",
    "enc_flush_vec",
    "enc_flush_pad",
    "enc_flush_labels",
    "enc_flush_patches",
    "enc_flush_relocs",
    "enc_flush_sib_cold",
    "tile_branch_patch",
    "tile_fn_data_fixup",
    "tile_patch_other",
    "fold_local_relocs",
    "func_body_other",
    "other_stages",
]

ev_scale_key = {
    "cyc": "cycles:u",
    "ins": "instructions:u",
    "rdx": "l2_request_g1.rd_blk_x:u",
    "ibs1": "instructions:u",
}

for ev in events:
    out_p = os.path.join(out_dir, f"part1_attr_{ev}.tsv")
    with open(out_p, "w") as out:
        hdr = ["corpus", "stat_total_M", "samples", "throttle"]
        for b in buckets:
            hdr.extend([f"{b}_pct", f"{b}_M"])
        out.write("\t".join(hdr) + "\n")
        for c in corpora:
            h = ip_hists[(c, ev)]
            if not h:
                continue
            tot = sum(h.values())
            thr_p = os.path.join(part1_dir, "rec", f"{c}_{ev}_throttle.txt")
            thr = open(thr_p).read().strip().split("=")[-1] if os.path.exists(thr_p) else "?"
            bcnt = {b: 0 for b in buckets}
            for ip, cnt in h.items():
                b = classify(ip, ip_to_frames.get(ip, []))
                bcnt[b] += cnt
            st_val = stats[c].get(ev_scale_key[ev], 0.0) / 1e6
            row = [c, f"{st_val:.4f}", str(tot), thr]
            for b in buckets:
                pct = (100.0 * bcnt[b] / tot) if tot else 0.0
                mval = st_val * (bcnt[b] / tot) if tot else 0.0
                row.extend([f"{pct:.3f}", f"{mval:.4f}"])
            out.write("\t".join(row) + "\n")
    print("Wrote", out_p)

# Also print a crisp human-readable summary table for cycles, insns, rdx, ibs1
print("\n=== PART 1 COMPLETE WfMop ROUND-TRIP COST SUMMARY (cycles:u in M) ===")
print(f"{'corpus':10s} {'tot_u':>7s} {'emit_fb':>7s} {'pr_ep':>6s} {'raw_c':>6s} {'mflsh':>6s} {'trim':>6s} {'retro':>6s} {'enc_v':>6s} {'enc_sr':>6s} {'sib_c':>6s} {'tpatch':>6s} {'TOTAL_MOP_RT':>12s}")
for c in corpora:
    h = ip_hists[(c, "cyc")]
    tot = sum(h.values())
    bcnt = {b: 0 for b in buckets}
    for ip, cnt in h.items():
        bcnt[classify(ip, ip_to_frames.get(ip, []))] += cnt
    cu = stats[c].get("cycles:u", 0.0) / 1e6
    m = lambda b: cu * (bcnt[b] / tot) if tot else 0.0
    emit_fb = m("mop_pack_store_fb")
    pr_ep = m("mop_prolog_epilog_emit")
    raw_c = m("mop_emit_raw_cold")
    mflsh = m("mop_maybe_flush")
    trim = m("prolog_trim_5302")
    retro = m("retro_sc_patch")
    enc_v = m("enc_flush_vec") + m("enc_flush_pad")
    enc_sr = m("enc_flush_labels") + m("enc_flush_patches") + m("enc_flush_relocs")
    sib_c = m("enc_flush_sib_cold")
    tpatch = m("tile_branch_patch") + m("tile_fn_data_fixup") + m("tile_patch_other")
    total_rt = emit_fb + pr_ep + raw_c + mflsh + trim + retro + enc_v + enc_sr + sib_c + tpatch
    print(f"{c:10s} {cu:7.3f} {emit_fb:7.3f} {pr_ep:6.3f} {raw_c:6.3f} {mflsh:6.3f} {trim:6.3f} {retro:6.3f} {enc_v:6.3f} {enc_sr:6.3f} {sib_c:6.3f} {tpatch:6.3f} {total_rt:12.3f}")
