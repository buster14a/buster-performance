#!/usr/bin/env python3
import csv
import statistics
import sys
from pathlib import Path


GROUPS = ("sqlite", "lua", "musl")
LABELS = ("base", "head", "base-again")
BINS = ((0, 32), (32, 128), (128, 512), (512, 2048), (2048, 8192), (8192, None))


def read_trace(path):
    rows = []
    with path.open() as trace:
        for line_num, line in enumerate(trace, 1):
            row = tuple(map(int, line.split()))
            if len(row) != 9 or any(field < 0 for field in row) or row[-1] == 0:
                raise ValueError(f"{path}:{line_num}: invalid optimizer trace row")
            rows.append(row)
    if not rows:
        raise ValueError(f"{path}: empty optimizer trace")
    return rows


def match_trace(expected, actual, path):
    if len(actual) != len(expected):
        raise ValueError(f"{path}: expected {len(expected)} functions, got {len(actual)}")
    for row_num, (left, right) in enumerate(zip(expected, actual), 1):
        if left[:-1] != right[:-1]:
            raise ValueError(f"{path}:{row_num}: IR input differs: {left[:-1]} and {right[:-1]}")


def load_group(directory, mode, group, rounds):
    traces = {}
    reference = read_trace(directory / f"{mode}-{group}-base-1.ticks")
    for label in LABELS:
        traces[label] = []
        for num in range(1, rounds + 1):
            path = directory / f"{mode}-{group}-{label}-{num}.ticks"
            trace = read_trace(path)
            match_trace(reference, trace, path)
            traces[label].append([row[-1] for row in trace])
    return [row[1] for row in reference], traces


def combine(groups, rounds):
    sizes = [size for group_sizes, _ in groups for size in group_sizes]
    traces = {
        label: [
            [ticks for _, group_traces in groups for ticks in group_traces[label][round_index]]
            for round_index in range(rounds)
        ]
        for label in LABELS
    }
    return sizes, traces


def summarize(writer, mode, group, sizes, traces):
    medians = {
        label: [statistics.median(each_function) for each_function in zip(*traces[label])]
        for label in LABELS
    }
    for lower, upper in [(None, None), *BINS]:
        indices = [i for i, size in enumerate(sizes)
                   if (lower is None or size >= lower) and (upper is None or size < upper)]
        if not indices:
            continue
        base, head, control = [sum(medians[label][i] for i in indices) for label in LABELS]
        round_ratios = [
            f"{sum(head_run[i] for i in indices) / sum(base_run[i] for i in indices):.6f}"
            for head_run, base_run in zip(traces["head"], traces["base"])
        ]
        writer.writerow((mode, group, lower, upper, len(indices), base, head, control,
                         f"{head / base:.6f}", f"{control / base:.6f}", " ".join(round_ratios)))


def main(directory, rounds):
    if rounds < 1:
        raise ValueError("at least one round is required")
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(("policy", "corpus", "ir_min", "ir_max_exclusive", "functions", "base_median_ticks_sum",
                     "head_median_ticks_sum", "base_again_median_ticks_sum", "head_over_base",
                     "base_again_over_base", "head_over_base_each_round"))
    for mode in ("default", "all"):
        measured = [load_group(directory, mode, group, rounds) for group in GROUPS]
        summarize(writer, mode, "combined", *combine(measured, rounds))
        for group, (sizes, traces) in zip(GROUPS, measured):
            summarize(writer, mode, group, sizes, traces)


if __name__ == "__main__":
    main(Path(sys.argv[1]), int(sys.argv[2]))
