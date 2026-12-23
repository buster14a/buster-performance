# sum.py RAW_DIR: ratios of head to main at each placement, from wf_bench --pair's raw lines (bal.sh): the mean of three
# fresh copies' medians after a run of the same file, arms main, head, head, main.
import collections, glob, os, re, statistics as st, sys
rows = collections.defaultdict(dict)
for f in glob.glob(sys.argv[1] + '/*.raw'):
    corpus, pad = os.path.basename(f)[:-4].rsplit('-', 1)
    samples = collections.defaultdict(list)
    for line in open(f):
        if 'state=self' in line and 'warmup' not in line:
            key = re.search(r'label=(\S+)', line).group(1), re.search(r'\bcopy=(\d+)', line).group(1)
            samples[key].append(float(re.search(r'wall_ns=(\d+)', line).group(1)))
    arms = collections.defaultdict(list)
    for (arm, _), v in samples.items():
        arms[arm].append(st.median(v))
    if len(arms) == 4:
        rows[corpus][int(pad)] = {a: st.mean(v) for a, v in arms.items()}
print('| | main, ms | head / main, mean | slowest placement | main again / main |\n| --- | ---: | ---: | ---: | ---: |')
for corpus in sorted(rows):
    r = [rows[corpus][p] for p in sorted(rows[corpus])]
    h = [(x['h1'] + x['h2']) / (x['m1'] + x['m2']) for x in r]
    k = [x['m2'] / x['m1'] for x in r]
    print('| %s, %d placements | %.2f | %.4f | %.4f | %.4f |' % (corpus, len(r), st.mean((x['m1'] + x['m2']) / 2e6 for x in r), st.mean(h), max(h), st.mean(k)))
    print('<!-- %s: %s -->' % (corpus, ' '.join('%d:%.4f' % (p, v) for p, v in zip(sorted(rows[corpus]), h))))
