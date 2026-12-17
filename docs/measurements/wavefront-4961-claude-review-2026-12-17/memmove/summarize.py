import sys, subprocess, collections
binary = sys.argv[1]
for path in sys.argv[2:]:
    rows = [l.split() for l in open(path) if l.startswith('mm ')]
    addrs = [r[1] for r in rows]
    out = subprocess.run(['addr2line', '-f', '-i', '-e', binary] + ['0x' + a for a in addrs], capture_output=True, text=True).stdout.split('\n')
    # with -i, inlined frames add lines; re-run without -i for the outermost function, and with -i for the innermost
    out1 = subprocess.run(['addr2line', '-f', '-e', binary] + ['0x' + a for a in addrs], capture_output=True, text=True).stdout.split('\n')
    by = collections.defaultdict(lambda: [0, 0])
    tot_calls = tot_bytes = 0
    for i, r in enumerate(rows):
        fn = out1[2 * i]
        line = out1[2 * i + 1].split('/')[-1]
        key = fn + ' (' + line + ')'
        by[key][0] += int(r[2]); by[key][1] += int(r[3])
        tot_calls += int(r[2]); tot_bytes += int(r[3])
    print('== %s: %d calls, %.2f MB' % (path.split('/')[-1], tot_calls, tot_bytes / 1e6))
    for k, (c, b) in sorted(by.items(), key=lambda kv: -kv[1][1])[:8]:
        print('  %8.3f MB %8d calls  %s' % (b / 1e6, c, k))
