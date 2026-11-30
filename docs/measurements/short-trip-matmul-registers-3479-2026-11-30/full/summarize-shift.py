# summarize-shift.py SHIFT_DIR: copy_u8's time per element (ps, the median over rounds, from each run's seconds and
# repetitions) for main at its placements, the shifted candidate with its loop where main's is, and the candidate at
# main's placements (run-shift.sh).
import sys, statistics
from pathlib import Path
root = Path(sys.argv[1])
rows = [('main', [0, 16, 32, 48]), ('candshift', [36, 52, 4, 20]), ('cand', [0, 16, 32, 48])]
for side, pads in rows:
    cells = []
    for pad in pads:
        v = []
        for f in sorted(root.glob(f'harness-{side}-znver5-{pad}-*.txt')):
            for line in f.read_text().splitlines():
                name, elements, reps, seconds, _, _ = line.split()
                if name == 'copy_u8':
                    v.append(float(seconds) / int(reps) / int(elements) * 1e12)
        cells.append(f'{pad:>2}: {statistics.median(v):.3f}')
    print(f'{side:10s} ' + '  '.join(cells))
