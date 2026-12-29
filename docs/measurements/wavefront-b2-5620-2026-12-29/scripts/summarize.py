#!/usr/bin/env python3
import sys, os, glob, statistics
from collections import defaultdict

def load_tsv(path):
    rows = []
    with open(path) as f:
        hdr = f.readline().strip().split('\t')
        for line in f:
            parts = line.strip().split('\t')
            if len(parts) != len(hdr):
                continue
            r = dict(zip(hdr, parts))
            r['round'] = int(r['round'])
            r['role'] = int(r['role'])
            r['per_iter'] = float(r['per_iter'])
            rows.append(r)
    return rows

def summarize_tag(tag_dir):
    files = sorted(glob.glob(os.path.join(tag_dir, '*.tsv')))
    if not files:
        return
    # group by (kernel, group, corpus, event, pad, round) -> {role: per_iter}
    data = defaultdict(dict)
    for f in files:
        for r in load_tsv(f):
            key = (r['kernel'], r['group'], r['corpus'], r['event'], r['pad'], r['round'])
            data[key][r['role']] = r['per_iter']
    # organize by (kernel, group, corpus, event) -> pad -> list of round dicts
    by_metric = defaultdict(lambda: defaultdict(list))
    for (kernel, group, corpus, event, pad, rnd), roles in sorted(data.items()):
        if len(roles) == 4:
            b_mean = 0.5 * (roles[0] + roles[2])
            t_mean = 0.5 * (roles[1] + roles[3])
            saved = b_mean - t_mean
            aa_base = abs(roles[0] - roles[2])
            aa_test = abs(roles[1] - roles[3])
            by_metric[(kernel, group, corpus, event)][pad].append((b_mean, t_mean, saved, aa_base, aa_test))
    tag = os.path.basename(tag_dir)
    print(f"=== {tag} ===")
    print(f"{'kernel':6s} {'grp':5s} {'corpus':7s} {'event':15s} {'pads':4s} {'rnds':4s} {'base':>12s} {'test':>12s} {'saved':>11s} {'save%':>7s} {'aa_b':>9s} {'aa_t':>9s} {'pad_saved':s}")
    for (kernel, group, corpus, event), pads in sorted(by_metric.items()):
        pad_meds = []
        pad_strs = []
        total_rnds = 0
        for pad in sorted(pads.keys(), key=int):
            entries = pads[pad]
            total_rnds += len(entries)
            bm = statistics.median(x[0] for x in entries)
            tm = statistics.median(x[1] for x in entries)
            sm = statistics.median(x[2] for x in entries)
            ab = statistics.median(x[3] for x in entries)
            at = statistics.median(x[4] for x in entries)
            pad_meds.append((bm, tm, sm, ab, at))
            pad_strs.append(f"p{pad}:{sm:+.0f}({100*sm/bm if bm else 0:+.2f}%)")
        bm = statistics.median(x[0] for x in pad_meds)
        tm = statistics.median(x[1] for x in pad_meds)
        sm = statistics.median(x[2] for x in pad_meds)
        ab = statistics.median(x[3] for x in pad_meds)
        at = statistics.median(x[4] for x in pad_meds)
        pct = 100.0 * sm / bm if bm != 0 else 0.0
        print(f"{kernel:6s} {group:5s} {corpus:7s} {event:15s} {len(pads):4d} {total_rnds:4d} {bm:12.0f} {tm:12.0f} {sm:+11.0f} {pct:+6.2f}% {ab:9.0f} {at:9.0f} {' '.join(pad_strs)}")

for d in sys.argv[1:]:
    summarize_tag(d)
