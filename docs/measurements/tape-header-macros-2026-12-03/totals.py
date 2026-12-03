"""Summarize Buster time-runs results for a set of translation units."""
from collections import defaultdict
import gzip
from pathlib import Path
import re
import statistics
import sys


def summarize(path):
    pattern = re.compile(
        r"run (\d+) list (\d+) (\w+) copy (\d+): ([\d.]+) ms wall, .*?, "
        r"(\d+) user cycles, .*?status (\d+)"
    )
    observations = defaultdict(dict)
    opener = gzip.open if path.suffix == ".gz" else open
    with opener(path, "rt") as source:
        for line in source:
            if not line.startswith("run "):
                continue
            match = pattern.fullmatch(line.rstrip())
            if not match:
                raise ValueError(f"unrecognized measurement in {path}: {line}")
            round_id, unit, build, copy, wall, cycles, status = match.groups()
            files = observations[build, round_id, copy]
            if status != "0" or unit in files:
                raise ValueError(f"unsuccessful or repeated measurement in {path}: {line}")
            files[unit] = (float(wall), int(cycles))

    if not observations:
        raise ValueError(f"no measurements in {path}")
    units = set.union(*(set(files) for files in observations.values()))
    totals = defaultdict(dict)
    for (build, round_id, copy), files in observations.items():
        if files.keys() != units:
            raise ValueError(f"incomplete file list for {build}, round {round_id}, copy {copy}")
        totals[build][round_id, copy] = tuple(map(sum, zip(*files.values())))
    baseline = totals.pop("base")
    for build, candidate in totals.items():
        if baseline.keys() != candidate.keys():
            raise ValueError(f"unpaired rounds or copies for {build}")
        for column, metric in enumerate(("wall ms", "user cycles")):
            before = statistics.median(row[column] for row in baseline.values())
            after = statistics.median(row[column] for row in candidate.values())
            change = 100 * (after / before - 1)
            print(f"{path.name}  {len(units)} files  {len(candidate)} totals  {metric}  "
                  f"{before:.3f} -> {after:.3f}  {change:+.2f}%")


if __name__ == "__main__":
    for argument in sys.argv[1:]:
        summarize(Path(argument))
