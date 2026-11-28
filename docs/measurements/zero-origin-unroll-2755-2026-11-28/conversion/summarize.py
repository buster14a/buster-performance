from pathlib import Path
from statistics import median
import sys

root = Path(sys.argv[1] if len(sys.argv) == 2 else 'receipts')
print('padding\trolled_cycles_per_element\told_unroll_cycles_per_element\tfixed_unroll_cycles_per_element\tintegration_cycles_per_element\tchange_from_rolled_pct\tchange_from_old_unroll_pct')
for pad in (0, 16, 32, 48):
    counts = {}
    for row in (root / f'{pad}.tsv').read_text().splitlines():
        mode, trial, repeats, elements, seconds, cycles, instructions, digest = row.split()
        assert int(cycles) > 0 and int(instructions) > 0 and float(seconds) > 0 and digest == 'ae24474f35a4b2e7'
        counts.setdefault(mode, {})[int(trial)] = int(cycles) / (int(repeats) * int(elements))
    modes = ('old_default', 'old_unroll', 'zero_unroll', 'combined')
    assert set(counts) == set(modes) and all(set(c) == set(range(6)) for c in counts.values())
    trials = range(1, 6)
    typical = [median(counts[m][r] for r in trials) for m in modes]
    changes = [100 * (median(counts['zero_unroll'][r] / counts[m][r] for r in trials) - 1) for m in modes[:2]]
    print(pad, *(f'{n:.6f}' for n in typical), *(f'{n:+.3f}' for n in changes), sep='\t')
