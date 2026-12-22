# arithmetic.py: the figures of the 22 December 2026 review, recomputed from the records they come from. Run from anywhere.
# Every input is a measured 9700X row in this repository, except where a line says "estimate" or "container".
import pathlib, re

M = pathlib.Path(__file__).resolve().parents[2]
BODY = M / 'wavefront-4961-body-mispredicts-2026-12-22'
CEILING = M / 'wavefront-4961-ceiling-2026-12-21'
REPLAY = M / 'wavefront-4961-replay-bound-2026-12-21'
REVIEW = M / 'wavefront-4961-ceiling-review-2026-12-17'
FLAGS = M / 'wavefront-four-llvm-options-5819-2026-12-22'
TOKENS = {'sqlite': 542541, 'raddbg': 1444835, 'lua': 194944}  # body tokens of the skeleton's traces
FINDER = {64: 103, 256: 143}  # container: instructions for 64 positions, counts/output.txt
PRICE = (0.12, 0.25)  # estimate: cycles an instruction, branch-free at the payoff model's price or port-bound


def heading(text):
    print(f'\n## {text}')


def cold(corpus):
    """Milliseconds of the merged build (#5823's head) after itself, mean over placements and copies."""
    values = []
    for log in FLAGS.glob(f'run1/pair_*_{corpus}.log'):
        values += [float(v) for v in re.findall(r'head copy \d+\s+after itself med=\s*([\d.]+) ms', log.read_text())]
    return sum(values) / len(values), len(values)


tsc = (REPLAY / '9700x/six-runs/tsc.txt').read_text()
cycles, ticks, ms = (float(re.search(p, tsc, re.M)[1]) for p in (r'^(\d+),,cycles', r'^(\d+),,msr/tsc/', r'^([\d.]+),msec'))
GHZ = cycles / ticks * (ticks / (ms * 1e6))
heading('Cold process today (measured)')
COLD = {}
for corpus in ('sqlite', 'raddbg', 'lua'):
    t, count = cold(corpus)
    COLD[corpus] = t * GHZ
    print(f'{corpus:7s} {t:7.3f} ms over {count} medians = {t * GHZ:6.1f} M cycles at {GHZ:.3f} GHz' + (f', {9507037 / t / 1e6:.3f} GB/s' if corpus == 'sqlite' else ''))

heading("The fused skeleton, by what it saves (measured arms; the finder's cost is an estimate)")
arms = {}
for line in (BODY / 'skeleton/skelall.txt').read_text().split('\n'):
    m = re.match(r'(.+?)\s+(sqlite|raddbg|lua) \w\s+(\d+) : cycles/token ([\d.]+)\s+insns/token ([\d.]+)\s+misses/token ([\d.]+)', line)
    if m:
        arms[m[2], m[1].strip(), int(m[3])] = tuple(float(m[i]) for i in (4, 5, 6))
for corpus in ('sqlite', 'raddbg', 'lua'):
    tests, threaded = arms[corpus, 'tests in order', 4096], arms[corpus, 'threaded', 4096]
    for count in (64, 256):
        fused = arms[corpus, 'fused, operand first', count]
        price = (threaded[0] - fused[0]) / (threaded[2] - fused[2])
        saved = tests[2] - fused[2]
        gross = saved * price * TOKENS[corpus] / 1e6
        net = [gross - FINDER[count] / 64 * p * TOKENS[corpus] / 1e6 for p in reversed(PRICE)]
        print(f'{corpus:7s} {count:3d} symbols: {tests[0] - fused[0]:.2f} cycles a token and {tests[1] - fused[1]:.1f} instructions under the tests; '
              f'{saved:.3f} mispredicts at {price:.1f} cycles = {gross:.2f} M; less the finder {net[0]:.2f} to {net[1]:.2f} M = '
              f'{100 * net[0] / COLD[corpus]:.1f} to {100 * net[1] / COLD[corpus]:.1f}% of a cold compile')

heading('Mispredicts by cause: the skeleton against the lowerer (measured; the classes are a reading of the source lines)')
for corpus in ('sqlite', 'raddbg'):
    script, tests = arms[corpus, 'call script', 4096][2], arms[corpus, 'tests in order', 4096][2]
    print(f'{corpus:7s} skeleton: {tests:.3f} a token = {tests - script:.3f} for the tests + {script:.3f} left when dispatch never misses (its reduction loop)')
    total = {}
    for row in (pathlib.Path(__file__).parent / f'sites-{corpus}.tsv').read_text().split('\n')[1:]:
        if row:
            cell = row.split('\t')
            total[cell[3]] = total.get(cell[3], 0.0) + float(cell[1])
    print(f'{"":7s} lowerer, top 60 sites: ' + ', '.join(f'{k} {v:.1f} K ({v * 1e3 / TOKENS[corpus]:.3f})' for k, v in sorted(total.items(), key=lambda x: -x[1])))

heading('What the replay floor covers (measured)')
table = (REPLAY / 'README.md').read_text()


def row(label, count):
    cells = re.search(re.escape(label) + r' \|(.+)\|', table)[1].split('|')
    return [float(c.replace(',', '').strip().split(' ')[0].rstrip('%')) for c in cells][:count]


names = ('sqlite3.c', 'shell.c', 'raddbg_main.c', 'radbin_main.c', 'lnk.c')
for name, stage, body, replayed, first in zip(names, row('| stock `FUNC_BODY`, M cycles (`--perf-stages 5`)', 5), row('| body tokens', 5), row('| replayed tokens', 5), row('| cycles a replayed token: first run', 5)):
    share = replayed * first / 1e6 / stage
    print(f'{name:14s} {100 * replayed / body:4.1f}% of the body tokens, {100 * share:4.1f}% of the stage\'s cycles; the rest runs at {(stage * 1e6 - replayed * first) / (body - replayed):.1f} cycles a token')

heading('17 to 21 December, same compile flags and tool, warm, one placement (measured)')


def stages(path):
    text = path.read_text()
    whole = re.search(r'cycles=([\d.]+)M insns=([\d.]+)M', text)
    body = re.search(r'^FUNC_BODY\s+([\d.]+)\s+([\d.]+)', text, re.M)
    return [float(whole[1]), float(whole[2]), float(body[1]), float(body[2])]


for corpus in ('sqlite', 'shell', 'raddbg', 'radbin', 'lnk'):
    old, new = stages(REVIEW / f'stages/e1_{corpus}.txt'), stages(REPLAY / f'9700x/six-runs/{corpus}/stages.txt')
    change = [100 * (b / a - 1) for a, b in zip(old, new)]
    print(f'{corpus:7s} all stages {old[0]:.1f}, {old[1]:.1f} -> {new[0]:.1f}, {new[1]:.1f} M ({change[0]:+.1f}% cycles, {change[1]:+.1f}% instructions); '
          f'FUNC_BODY {old[2]:.1f}, {old[3]:.1f} -> {new[2]:.1f}, {new[3]:.1f} M ({change[2]:+.1f}%, {change[3]:+.1f}%)')

heading("sqlite3.c by stage, a token (measured, before #5818, #5821 and #5823)")
text = (CEILING / 'skip-scan/stages/ab_sqlite_skip_2.txt').read_text()
for name, c, i, ipc, _, miss in re.findall(r'^([A-Z_]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)$', text.split('Pass 2')[0], re.M):
    print(f'{name:10s} {float(c):6.2f} M cycles, {float(i) * 1e6 / 671739:6.1f} instructions, {float(miss) * 1e3 / 671739:.3f} mispredicts, IPC {ipc}')

heading('Ceilings for sqlite3.c, cold (estimates and bounds)')


def speed(m):
    return f'{m:.1f} M cycles, {m / GHZ:.2f} ms, {9507037 / (m / GHZ) / 1e6:.2f} GB/s'


c = COLD['sqlite']
print('today:', speed(c))
print('#5822 at its least (64 symbols), nothing else:', speed(c - 1.6))
print('#5822 at its most (256 symbols) and #5349\'s 0.5 M:', speed(c - 2.2 - 0.5))
print("the ceiling record's attainable, 43.5 to 41 M of its own 49.8 M:", ' to '.join(f'{9507037 / 8.75e6 * 49.8 / x:.2f}' for x in (43.5, 41.0)), 'GB/s')
late = 222e3 * 26 / 1e6 + 0.8 * 8.2 + 2.9 + 0.9
print(f"its bound, 35 M with FUNC_BODY at 14; at the later record's fit FUNC_BODY is {late:.1f}: {9507037 / 8.75e6 * 49.8 / 35:.2f} and {9507037 / 8.75e6 * 49.8 / (35 - 14 + late):.2f} GB/s")
print(f'FUNC_BODY (21.6 M) free: {speed(c - 21.6)}, {c / (c - 21.6):.2f}x')

heading('Gates')
print(f'#5822: 6% of FUNC_BODY on sqlite3.c = {0.06 * 21.6:.2f} M = {100 * 0.06 * 21.6 / c:.1f}% of a cold compile, {0.06 * 21.6e6 / TOKENS["sqlite"]:.1f} cycles a body token; '
      f'3% on raddbg_main.c = {0.03 * 54.9:.2f} M = {100 * 0.03 * 54.9 / COLD["raddbg"]:.1f}%, {0.03 * 54.9e6 / TOKENS["raddbg"]:.1f} cycles')
print(f'#5728 with members and literals in the key: sqlite3.c {1.6 * 26.9 / 36:.1f} to {2.4 * 26.9 / 36:.1f} M against 2.6; raddbg_main.c {7.7 * 36 / 54.3:.1f} to {9.5 * 36 / 54.3:.1f} M against 9.2')
covered = 0.73 * TOKENS['sqlite']
print(f"#5736: today's evaluator takes 5.95 M cycles and 13.56 M instructions over 73% of the body tokens = {5.95e6 / covered:.1f} and {13.56e6 / covered:.0f} a token; "
      f'at 10 cycles a kernel saves {5.95 - covered * 10 / 1e6:.1f} M, at 20 it loses {covered * 20 / 1e6 - 5.95:.1f} M')
