import re, sys
def loops(path, landmark):
    lines = open(path).read().split("\n")
    addr = {}
    for i, l in enumerate(lines):
        m = re.match(r"\s*([0-9a-f]+):\t", l)
        if m: addr[int(m.group(1), 16)] = i
    at = [i for i, l in enumerate(lines) if landmark in l][0]
    found = []
    for i, l in enumerate(lines):
        m = re.match(r"\s*[0-9a-f]+:\tj\w+\s+([0-9a-f]+) <", l)
        if m:
            t = addr.get(int(m.group(1), 16))
            if t is not None and t <= at <= i:
                found.append((i - t + 1, t, i))
    return sorted(found), lines
for path in sys.argv[2:]:
    f, lines = loops(path, sys.argv[1])
    print(path, [(n, t + 1, i + 1) for (n, t, i) in f[:4]])
