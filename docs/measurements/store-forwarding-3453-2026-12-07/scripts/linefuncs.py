# linefuncs.py SOURCE_DIRECTORY < lines: each line "COUNT ADDRESS FILE:LINE"; sums the counts by the function of the
# file that the line is in (the last line before it that starts a definition at column 0).
import collections
import os
import re
import sys

directory = sys.argv[1]
starts = {}

def functions(name):
    if name not in starts:
        found = []
        try:
            with open(os.path.join(directory, name), errors="replace") as source:
                for number, text in enumerate(source, 1):
                    match = re.match(r"^(?:static |BUSTER_[A-Z_]+ )+.*?\b([a-z_0-9]+)\(", text)
                    if match and not text.rstrip().endswith(";"):
                        found.append((number, match.group(1)))
        except OSError:
            pass
        starts[name] = found
    return starts[name]

totals = collections.Counter()
for line in sys.stdin:
    parts = line.split()
    if len(parts) < 3:
        continue
    count = int(parts[0])
    where = parts[2]
    path, _, number = where.rpartition(":")
    name = os.path.basename(path)
    function = name + ":?"
    if number.isdigit():
        for start, candidate in functions(name):
            if start <= int(number):
                function = candidate
            else:
                break
    totals[function] += count
total = sum(totals.values())
print(total, "total")
for function, count in totals.most_common(40):
    print(count, function)
