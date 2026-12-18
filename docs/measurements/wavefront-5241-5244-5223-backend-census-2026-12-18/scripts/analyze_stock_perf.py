#!/usr/bin/env python3
"""Attribute flat perf record IP histograms to exact inline functions & source lines using addr2line -f -i."""
import subprocess, sys, os, json

bin_path = sys.argv[1]
perf_dir = sys.argv[2]
out_tsv  = sys.argv[3]

corpora = ["sqlite3", "shell", "lua33", "musl1336", "radbin", "lnk", "raddbg"]

# 1. Read stock perf stat cycles:u for each corpus
stat_cyc_u = {}
stat_cyc_k = {}
stat_ins_u = {}
stat_flt   = {}
for c in corpora:
    p = os.path.join(perf_dir, f"stat_{c}.json")
    if not os.path.exists(p): continue
    for line in open(p):
        line = line.strip()
        if not line: continue
        try:
            d = json.loads(line)
        except Exception:
            continue
        ev = d.get("event", "")
        val = float(d.get("counter-value", 0.0))
        pct = float(d.get("event-runtime", 0.0))
        if ev == "cycles:u": stat_cyc_u[c] = val
        elif ev == "cycles:k": stat_cyc_k[c] = val
        elif ev == "instructions:u": stat_ins_u[c] = val
        elif ev == "minor-faults": stat_flt[c] = val

# 2. Collect all unique IPs across all corpora to batch one fast addr2line call
all_ips = set()
ip_hists = {}
for c in corpora:
    hp = os.path.join(perf_dir, f"flat_{c}_ip_hist.txt")
    h = {}
    if os.path.exists(hp):
        for line in open(hp):
            parts = line.split()
            if len(parts) == 2:
                ip = parts[0]
                if not ip.startswith("0x"): ip = "0x" + ip
                cnt = int(parts[1])
                h[ip] = h.get(ip, 0) + cnt
                all_ips.add(ip)
    ip_hists[c] = h

ip_list = sorted(all_ips)
ip_to_frames = {}
if ip_list:
    # addr2line -f -i outputs pairs of (func, file:line) for each IP; use --addresses (-a) to delimit!
    proc = subprocess.run(
        ["addr2line", "-a", "-f", "-i", "-e", bin_path],
        input="\n".join(ip_list) + "\n",
        text=True, capture_output=True, check=True
    )
    cur_ip = None
    lines = proc.stdout.splitlines()
    i = 0
    while i < len(lines):
        ln = lines[i].strip()
        if ln.startswith("0x"):
            # Normalize hex to match ip_list (addr2line pads with leading zeros)
            cur_ip = hex(int(ln, 16))
            ip_to_frames[cur_ip] = []
            i += 1
        elif cur_ip is not None and i + 1 < len(lines):
            fn = ln
            loc = lines[i + 1].strip()
            ip_to_frames[cur_ip].append((fn, loc))
            i += 2
        else:
            i += 1

def classify_frames(frames):
    """Classify an IP's inline stack (innermost first) by both function name and exact source line."""
    if not frames:
        return "other"
    all_fns = [f for f, _ in frames]
    # Check exact line numbers first (critical for -gline-tables-only where inlined functions report caller name + callee line!)
    for fn, loc in frames:
        if "c_wavefront_lower.c:" in loc:
            try:
                lno = int(loc.split(":")[-1].split()[0])
            except Exception:
                lno = -1
            if 734 <= lno <= 743:
                return "member_l1_put"
            if 969 <= lno <= 983:
                return "member_lookup_inline"
            if 985 <= lno <= 1001:
                return "member_lookup_fi"
            if 893 <= lno <= 927:
                return "member_lookup_l2"
            if 930 <= lno <= 967:
                return "member_lookup_l2_fi"
            if 746 <= lno <= 831:
                return "member_insert"
            if 834 <= lno <= 872:
                return "member_update_cold"
            if 421 <= lno <= 541:
                return "structure_tile"
            if 340 <= lno <= 417:
                return "structure_tail_cold"
        elif "c_wavefront.c:" in loc:
            try:
                lno = int(loc.split(":")[-1].split()[0])
            except Exception:
                lno = -1
            if 1804 <= lno <= 1831:
                return "reset_member_l1"
            if 1832 <= lno <= 1846:
                return "reset_members_l2"
    if "wf_member_l1_put" in all_fns:
        return "member_l1_put"
    if "wf_member_lookup_l2_fi" in all_fns:
        return "member_lookup_l2_fi"
    if "wf_member_lookup_l2" in all_fns:
        return "member_lookup_l2"
    if "wf_member_lookup_fi" in all_fns:
        return "member_lookup_fi"
    if "wf_member_lookup" in all_fns:
        return "member_lookup_inline"
    if "wf_member_insert" in all_fns:
        return "member_insert"
    if "wf_member_update_cold" in all_fns:
        return "member_update_cold"
    if "wf_structure_tail_cold" in all_fns:
        return "structure_tail_cold"
    if "wf_structure_tile" in all_fns:
        return "structure_tile"
    if "wf_engine_reset_warm" in all_fns:
        return "reset_warm_other"
    return "other"

buckets = [
    "member_lookup_inline", "member_lookup_fi", "member_lookup_l2", "member_lookup_l2_fi",
    "member_l1_put", "member_insert", "member_update_cold",
    "reset_member_l1", "reset_members_l2", "reset_warm_other",
    "structure_tile", "structure_tail_cold"
]

with open(out_tsv, "w") as out:
    hdr = ["corpus", "cycles_u_M", "cycles_k_M", "ins_u_M", "minor_faults", "total_samples", "throttle"]
    for b in buckets:
        hdr.extend([f"{b}_pct", f"{b}_Mcyc"])
    out.write("\t".join(hdr) + "\n")
    for c in corpora:
        h = ip_hists[c]
        tot = sum(h.values())
        thr_p = os.path.join(perf_dir, f"flat_{c}_throttle.txt")
        thr = open(thr_p).read().strip().split("=")[-1] if os.path.exists(thr_p) else "?"
        bcnt = {b: 0 for b in buckets}
        for ip, cnt in h.items():
            norm_ip = hex(int(ip, 16))
            b = classify_frames(ip_to_frames.get(norm_ip, []))
            if b in bcnt:
                bcnt[b] += cnt
        cu = stat_cyc_u.get(c, 0.0) / 1e6
        ck = stat_cyc_k.get(c, 0.0) / 1e6
        iu = stat_ins_u.get(c, 0.0) / 1e6
        fl = stat_flt.get(c, 0.0)
        row = [c, f"{cu:.3f}", f"{ck:.3f}", f"{iu:.3f}", f"{fl:.0f}", str(tot), str(thr)]
        for b in buckets:
            pct = (100.0 * bcnt[b] / tot) if tot > 0 else 0.0
            mcyc = cu * (bcnt[b] / tot) if tot > 0 else 0.0
            row.extend([f"{pct:.3f}", f"{mcyc:.4f}"])
        out.write("\t".join(row) + "\n")
print(f"Wrote {out_tsv}")
