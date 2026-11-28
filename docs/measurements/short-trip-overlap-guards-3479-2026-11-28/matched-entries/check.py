from pathlib import Path
import sys
expect={(r[0],r[1]):r[-1] for s in Path('clang.tsv').read_text().splitlines() if (r:=s.split())}
p=Path(sys.argv[1])
rows=[l.split() for l in p.read_text().splitlines()]
assert len(rows)==(300 if p.suffix=='.verify' else 1800)
assert len({tuple(r[:4]) for r in rows})==len(rows)
assert all(expect[r[2],r[3]]==r[-1] and int(r[4])>0 and float(r[5])>=0 for r in rows)
