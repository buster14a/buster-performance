#!/usr/bin/env python3
"""bisect-fix.py ISSUE CONFIGURATION OLDER NEWER: the merge on main's first-parent line between two revisions at which a development program's verdict changes.

build-fast.sh builds the driver of each revision asked for. OLDER and NEWER have to differ. A revision whose verdict is unsure is stepped over.
With UNSURE_IS_RIGHT=1 it counts as right, for a defect that hid behind another refusal. Prints the merge, its pull request, the verdict on its first parent and its own."""
import importlib.util
import os
import pathlib
import re
import subprocess
import sys

here = pathlib.Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("programs", here / "run-programs.py")
programs = importlib.util.module_from_spec(spec)
spec.loader.exec_module(programs)
BUSTER = os.environ.get("BUSTER", "/home/user/buster")


def verdict(issue, on, rev, seen):
    if rev not in seen:
        subprocess.run(["bash", str(here / "build-fast.sh"), rev, "cc" if on == "cc" else "opt"], check=True)
        seen[rev] = programs.run((programs.here / "programs" / (issue + ".sh"), on, rev)).split("\t")[3]
        if os.environ.get("UNSURE_IS_RIGHT") and seen[rev] == "unsure":
            seen[rev] = "right"
    return seen[rev]


def main():
    issue, on, older, newer = sys.argv[1:5]
    log = subprocess.run(["git", "-C", BUSTER, "log", "--first-parent", "--reverse", "--abbrev=8", "--format=%h\t%cI\t%s", "%s..%s" % (older, newer)], capture_output=True, text=True, check=True).stdout
    merges = [line.split("\t", 2) for line in log.splitlines()]
    seen = {}
    before, after = verdict(issue, on, older, seen), verdict(issue, on, newer, seen)
    assert before != after and "unsure" not in (before, after), (before, after)
    low, high = -1, len(merges) - 1 # low has the older verdict, high the newer
    while high - low > 1:
        order = sorted(range(low + 1, high), key=lambda i: abs(2 * i - low - high))
        for middle in order:
            now = verdict(issue, on, merges[middle][0], seen)
            if now != "unsure":
                break
        else:
            break
        if now == before:
            low = middle
        else:
            high = middle
    parent = merges[low][0] if low >= 0 else older
    found = re.search(r"#(\d+)", merges[high][2])
    print("\t".join((issue, on, merges[high][0], merges[high][1], found.group(1) if found else "", "%s on %s, %s on it" % (before, parent, after), "%d revisions asked" % len(seen))), flush=True)


if __name__ == "__main__":
    main()
