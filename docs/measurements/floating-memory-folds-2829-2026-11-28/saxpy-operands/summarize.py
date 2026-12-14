from collections import defaultdict
from pathlib import Path
from statistics import median

root = Path(__file__).resolve().parent
print('experiment\tplacement\tconfiguration\tcycles_per_element\tinstructions_per_element')
for name in ('production', 'forms'):
    expected = 6 if name == 'production' else 8
    for pad in (0, 16, 32, 48):
        measurements = defaultdict(list)
        for row in (root/name/'receipts'/f'{pad}.tsv').read_text().splitlines():
            mode, trial, calls, length, seconds, cycles, instructions, digest = row.split()
            elements = int(calls) * int(length)
            assert digest == '69a231ea57d0b932' and float(seconds) > 0 and min(int(cycles), int(instructions)) > 0
            measurements[mode].append((int(cycles)/elements, int(instructions)/elements))
        assert len(measurements) == expected and all(len(r) == 6 for r in measurements.values())
        for mode, values in sorted(measurements.items()):
            print(name, pad, mode, *(f'{median(v):.6f}' for v in zip(*values)), sep='\t')
