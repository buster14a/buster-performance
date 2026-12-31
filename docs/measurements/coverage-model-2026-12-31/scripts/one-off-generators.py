#!/usr/bin/env python3
"""one-off-generators.py OUT.tsv: the Python scripts of this repository's records since 17 December 2026 that import `random` and start a program:
generators that a session wrote for one piece of work. From the root of buster-performance, at the commit in the output's first line."""
import collections
import re
import subprocess
import sys

commit = subprocess.run(["git", "rev-parse", "--short=10", "HEAD"], capture_output=True, text=True).stdout.strip()
files = subprocess.run(["git", "ls-files", "docs/measurements"], capture_output=True, text=True).stdout.split("\n")
rows = []
for path in files:
    if path.endswith(".py"):
        record = path.split("/")[2]
        date = re.search(r"(\d{4}-\d{2}-\d{2})$", record)
        if date and date.group(1) >= "2026-12-17" and not record.startswith("coverage-model"):
            text = open(path, errors="replace").read()
            if re.search(r"^\s*(import .*\brandom\b|from random)", text, re.M) and re.search(r"subprocess|clang|buster|argv", text):
                about = re.search(r'^(?:#[^!]|""")\s*(.*)', text, re.M)
                rows.append((record, path.split("/")[-1], text.count("\n"), re.sub(r"\s+", " ", about.group(1))[:140] if about else ""))
with open(sys.argv[1], "w") as out:
    out.write("record\tscript\tlines\twhat it says about itself\n")
    for row in rows:
        out.write("\t".join(str(x) for x in row) + "\n")
print("at %s: %d scripts, %d lines, %d names, %d records" % (commit, len(rows), sum(r[2] for r in rows), len({r[1] for r in rows}), len({r[0] for r in rows})))
print(", ".join("%s %d" % item for item in collections.Counter(r[0] for r in rows).most_common(5)))
