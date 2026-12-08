#!/usr/bin/env python3
import glob, os, re, statistics, sys

def parse_file(path):
    blocks = []
    cur = None
    with open(path) as f:
        for line in f:
            m = re.match(r"link-foreign:\s+([0-9.]+)\s+ms", line)
            if m:
                cur = {"total": float(m.group(1))}
                continue
            if cur is None:
                continue
            m = re.match(r"\s+(resolve|convert|write)\s+([0-9.]+)\s+ms(.*)", line)
            if m:
                sec, val, rest = m.group(1), float(m.group(2)), m.group(3)
                cur[sec] = val
                for sub_k, sub_v in re.findall(r"(headers|symbols|debug|chunks|open)\s+([0-9.]+)", rest):
                    cur[f"{sec}.{sub_k}"] = float(sub_v)
            elif line.startswith("exit "):
                blocks.append(cur)
                cur = None
    return blocks

def main():
    d = sys.argv[1]
    cols = sys.argv[2].split(",") if len(sys.argv) > 2 else ["base", "wave3", "wave4", "buster_ld"]
    keys = ["total", "resolve", "resolve.headers", "resolve.symbols", "convert", "convert.debug", "write", "write.chunks"]
    by_wl = {}
    for path in sorted(glob.glob(os.path.join(d, "*.txt"))):
        base = os.path.basename(path)[:-4]
        parts = base.split(".")
        if len(parts) != 3:
            continue
        inp, mode, cfg = parts
        cfg_n = cfg[:-3] if cfg.endswith("_1t") else cfg
        blocks = parse_file(path)
        if not blocks:
            continue
        by_wl.setdefault((inp, mode), {})[cfg_n] = {k: statistics.median(b[k] for b in blocks if k in b) for k in keys if all(k in b for b in blocks)}
    for (inp, mode), cfgs in sorted(by_wl.items()):
        print(f"### {inp}.{mode}")
        print("| Metric | " + " | ".join(cols) + " |")
        print("| --- | " + " | ".join("---:" for _ in cols) + " |")
        for k in keys:
            vals = [f"{cfgs[c][k]:.3f}" if c in cfgs and k in cfgs[c] else "" for c in cols]
            print(f"| {k} | " + " | ".join(vals) + " |")
        print()

if __name__ == "__main__":
    main()
