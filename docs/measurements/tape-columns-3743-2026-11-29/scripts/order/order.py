# order.py DIR RESULTS: the same statements grouped by form and shuffled, through the instrumented generator: cycles,
# instructions and mispredictions a statement by form, for each order; one compile a process (the mean of the
# processes) and 31 compiles in a process. DIR has cap-grouped, cap-shuffled and the two order files; RESULTS the
# marks' files of run-order.sh. A mark's read is taken out at the cost the sqlite3 runs gave it (29.0 cycles, 24.5
# instructions).
import collections, glob, struct, sys
sys.path.insert(0, sys.argv[1] + '/../trace')
import steps
D = sys.argv[1]; R = sys.argv[2]
READ = {'cycles': 29.0, 'instructions': 24.5, 'misses': 0.0}
def load(name, event, warm):
    files = [R + '/%s-%s-warm.txt' % (name, event)] if warm else sorted(glob.glob(R + '/%s-%s-[0-9]*.txt' % (name, event)))
    cols = [[(lambda v: 0.0 if v > 1e15 else v)(float(l)) for l in open(f) if not l.startswith("#")] for f in files]   # (a count that stepped back a little across a switch reads as 2^64)
    n = len(cols[0])
    return [sum(c[i] for c in cols) / len(cols) - READ[event] for i in range(n)], len(files)
out = {}
for name in ('grouped', 'shuffled'):
    S = steps.load('%s/cap-%s' % (D, name))
    I = steps.intervals(S)
    order = [l.rstrip('\n').split(' ', 2) for l in open('%s/%s.order.txt' % (D, name))]
    body = [i for i, x in enumerate(I) if x[0] == 'body'][2:2 + len(order)]   # past the helper function's two
    assert len(body) == len(order)
    for warm in (False, True):
        vals = {}
        for event in ('cycles', 'instructions', 'misses'):
            vals[event], nfiles = load(name, event, warm)
        acc = collections.defaultdict(lambda: [0.0, 0.0, 0.0, 0])
        for i, (form, part, text) in zip(body, order):
            a = acc[text]
            for k, event in enumerate(('cycles', 'instructions', 'misses')):
                a[k] += vals[event][i] + vals[event][i + 1]      # the body and what follows it up to the next statement
            if part == '0': a[3] += 1
        out[(name, warm)] = (acc, nfiles)
for warm in (False, True):
    g, ng = out[('grouped', warm)]; s, ns = out[('shuffled', warm)]
    print('%s' % ('31 compiles in a process' if warm else 'one compile a process, the mean of %d processes' % ng))
    print('  %-34s %27s   %27s   %s' % ('', 'grouped: cyc instr miss', 'shuffled: cyc instr miss', 'shuffled over grouped, cycles'))
    tg = [0, 0, 0, 0]; ts = [0, 0, 0, 0]
    for text in g:
        a = g[text]; b = s[text]
        print('  %-34s %8.1f %8.1f %6.2f     %8.1f %8.1f %6.2f     %.2f' % (text, a[0] / a[3], a[1] / a[3], a[2] / a[3], b[0] / b[3], b[1] / b[3], b[2] / b[3], b[0] / a[0]))
        for k in range(4): tg[k] += a[k]; ts[k] += b[k]
    print('  %-34s %8.1f %8.1f %6.2f     %8.1f %8.1f %6.2f     %.2f' % ('all', tg[0] / tg[3], tg[1] / tg[3], tg[2] / tg[3], ts[0] / ts[3], ts[1] / ts[3], ts[2] / ts[3], ts[0] / tg[0]))
