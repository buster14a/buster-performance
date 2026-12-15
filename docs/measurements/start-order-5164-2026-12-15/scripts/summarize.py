# Summarize #5156's 9700X runs: for each benchmark line of buster's own code, the median of three rounds per arm and
# the head/base ratio. Usage: python3 -I summarize.py OUT_DIR
import os, re, statistics, sys
out = sys.argv[1]
num = re.compile(r'-?\d+(?:\.\d+)?')
rows = {}
order = []
for name in ("assembler", "executable", "foreign-linkers", "link"):
    for arm in ("base", "head"):
        for rnd in (1, 2, 3):
            path = os.path.join(out, f"{name}-{arm}-{rnd}.txt")
            if not os.path.exists(path):
                continue
            lines = open(path, errors="replace").read().splitlines()
            section = ""
            for i, line in enumerate(lines):
                if re.match(r'^\S.*:\s*$', line) or re.match(r'^ \S[^:]*:\s*$', line):
                    section = line.strip()
                if name == "assembler":
                    if re.match(r'^\s+lex\s+parse', line) and i + 1 < len(lines):
                        vals = num.findall(lines[i + 1])
                        key = (name, "total ms (lex+parse+match+layout+encode+object)")
                        value = float(vals[6])
                    else:
                        continue
                elif name == "link":
                    m = re.match(r'^\s+(link-foreign.*?)\s{2,}(\d+\.\d+) us', line)
                    if not m:
                        continue
                    key = (name, section + " | " + m.group(1).strip())
                    value = float(m.group(2))
                elif name == "foreign-linkers":
                    m = re.match(r'^\s+(vector\s+\d+ lanes?)\s+(\d+\.\d+) us', line)
                    if not m:
                        continue
                    key = (name, section + " " + m.group(1))
                    value = float(m.group(2))
                else:
                    m = re.match(r'^\s+(.*?)\s+(\d+\.\d+) (us|ns per \w+)', line)
                    if not m or "floor" in line:
                        continue
                    key = (name, section[:60] + " | " + m.group(1) + " (" + m.group(3) + ")")
                    value = float(m.group(2))
                if key not in rows:
                    rows[key] = {"base": [], "head": []}
                    order.append(key)
                rows[key][arm].append(value)
ratios = []
print("benchmark\tline\tbase median\thead median\thead/base\tbase runs\thead runs")
for key in order:
    b, h = rows[key]["base"], rows[key]["head"]
    if not b or not h:
        continue
    mb, mh = statistics.median(b), statistics.median(h)
    r = mh / mb if mb else float("nan")
    ratios.append((key[0], r))
    print(f"{key[0]}\t{key[1]}\t{mb:.3f}\t{mh:.3f}\t{r:.3f}\t{len(b)}\t{len(h)}")
for name in ("assembler", "executable", "foreign-linkers", "link"):
    rs = [r for n, r in ratios if n == name]
    if rs:
        g = 1.0
        for r in rs:
            g *= r
        print(f"# {name}: {len(rs)} lines, geometric mean head/base {g ** (1 / len(rs)):.3f}, min {min(rs):.3f}, max {max(rs):.3f}")
