# counters.py STAT.txt: the median of each compiler's rounds of st.sh: the benchmark's parse time and perf stat's counts.
import statistics, sys
rows = {}
for line in open(sys.argv[1]):
    left, right = line.split('|')
    x = left.split()
    counts = {item.split(',')[1]: int(item.split(',')[0]) for item in right.split()}
    rows.setdefault((x[1], int(x[2]), x[0]), []).append((float(x[4]), counts))
print('| Workload | Functions | Compiler | Parse ms | Branches | Branch misses | L1 instruction-cache misses | L1 data-cache misses |')
print('| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: |')
for key in sorted(rows, key=lambda k: (k[0], k[1], {'m4': 0, 'd1': 1, 'n2': 2}[k[2]])):
    r = rows[key]
    median = lambda event: int(statistics.median(c[event] for _, c in r))
    print(f'| {key[0]} | {key[1]} | {key[2]} | {statistics.median(p for p, _ in r):.3f} | {median("branches:u"):,} | {median("branch-misses:u"):,} | {median("L1-icache-load-misses:u"):,} | {median("L1-dcache-load-misses:u"):,} |')
