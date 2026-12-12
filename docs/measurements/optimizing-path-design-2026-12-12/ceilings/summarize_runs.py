# Prints each table of the ceilings runs with every numeric cell as "median (min to max)" over the run files given.
import statistics
import sys

runs = [open(path).read().split('\n') for path in sys.argv[1:]]
for rows in zip(*runs):
    first = rows[0]
    if not first.startswith('|') or '---' in first:
        print(first)
        continue
    cells = [row.split('|') for row in rows]
    out = []
    for column in zip(*cells):
        text = column[0].strip()
        percent = text.endswith('%') and len(text) > 1
        try:
            values = [float(value.strip().rstrip('%')) for value in column]
        except ValueError:
            out.append(column[0])
            continue
        if text.isdigit() and len(set(column)) == 1:
            out.append(column[0])
            continue
        digits = len(text.rstrip('%').split('.')[1]) if '.' in text else 0
        middle = statistics.median(values)
        suffix = '%' if percent else ''
        if max(values) - min(values) <= 0.02 * abs(middle) or max(values) == min(values):
            out.append(f' {middle:.{digits}f}{suffix} ')
        else:
            out.append(f' {middle:.{digits}f}{suffix} ({min(values):.{digits}f} to {max(values):.{digits}f}) ')
    print('|'.join(out))
