#!/usr/bin/env python3
"""Parse perf stat -j outputs, enforce 100.00% running share (zero multiplexing), and print summary table."""
import json, pathlib, sys


def parse_perf_json(path: pathlib.Path):
    rows = []
    for line in path.read_text().splitlines():
        line = line.strip()
        if not line or not line.startswith("{"):
            continue
        obj = json.loads(line)
        if "event" not in obj:
            continue
        rows.append(obj)
    return rows


def main() -> None:
    out_dir = pathlib.Path(sys.argv[1])
    tags = ["musl_pooled", "musl_nopool", "lua_pooled", "lua_nopool", "ctest_pooled", "ctest_nopool"]
    print("tag\tpass\tevent\tvalue\tpct_running\tvariance_pct")
    any_mux = False
    for tag in tags:
        for p in ("p1", "p2", "p3"):
            fp = out_dir / f"perfstat_{tag}_{p}.json"
            if not fp.exists():
                continue
            for obj in parse_perf_json(fp):
                ev = obj.get("event", "")
                val = obj.get("counter-value", "")
                pct = float(obj.get("pcnt-running", 0.0))
                var = obj.get("variance", "")
                if pct < 99.999:
                    any_mux = True
                print(f"{tag}\t{p}\t{ev}\t{val}\t{pct:.2f}\t{var}")
    if any_mux:
        print("WARNING: MULTIPLEXING DETECTED (pcnt-running < 100.00%)", file=sys.stderr)
        sys.exit(2)
    print("ALL_PERF_STAT_RUNNING_SHARE=100.00%")


if __name__ == "__main__":
    main()
