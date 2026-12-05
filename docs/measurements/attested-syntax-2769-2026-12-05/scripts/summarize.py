"""Summarize the per-round samples and perf stat CSV files written by native.sh."""

import csv
from collections import Counter, defaultdict
from pathlib import Path
from statistics import median

RESULTS = Path(__file__).resolve().parents[1] / "results"
# Setup, populating the memo after reading, and materializing the skip bitmap.
OUTSIDE_PASSES = {
    "check_attested_after", "check_attested_close", "check_attested_events",
    "check_attested_lane_close", "check_attested_lane_open", "check_attested_mark_bits",
    "check_attested_mark_body", "check_attested_mark_list", "check_attested_memo_add",
    "check_attested_memo_load", "check_attested_memo_load_alone", "check_attested_memo_save",
    "check_attested_open", "check_attested_unit_arrays", "check_attested_view",
}


def summarize(path):
    counts = Counter()
    counters = defaultdict(list)
    for round_no in range(1, 6):
        profile = path / f"profile-{round_no}.txt"
        for line in profile.read_text().splitlines():
            symbol, samples = line.split()
            counts[symbol.split(".buster_split")[0]] += int(samples)
        for mode in ("memo", "off"):
            with (path / f"{mode}-{round_no}.csv").open() as source:
                for row in csv.reader(source):
                    if len(row) > 2 and row[0].isdigit():
                        counters[mode, row[2]].append(int(row[0]))
    total = counts.pop("TOTAL")
    passes = sum(n for symbol, n in counts.items() if symbol not in OUTSIDE_PASSES)
    all_symbols = sum(counts.values())
    print(f"{path.parent.name}/{path.name}    {total:,} samples")
    print(f"  passes        {passes:,} ({100 * passes / total:.4f}%)")
    print(f"  all symbols   {all_symbols:,} ({100 * all_symbols / total:.4f}%)")
    for mode in ("memo", "off"):
        for event in ("cycles:u", "instructions:u", "page-faults"):
            values = counters[mode, event]
            if len(values) != 5:
                raise ValueError(f"{path}: expected five {mode} {event} measurements")
            print(f"  {mode} {event} median  {median(values):,}")


if __name__ == "__main__":
    for headers in ("original", "verified"):
        for revision in ("base", "head"):
            summarize(RESULTS / headers / revision)
