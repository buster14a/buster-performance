# Counts clang's loop-vectorizer remarks by reason, one line a loop (the first reason a loop gets).
#   clang -O3 -march=znver5 -S -o /dev/null -Rpass=loop-vectorize -Rpass-missed=loop-vectorize \
#         -Rpass-analysis=loop-vectorize FILE.c 2> remarks.txt ; python3 census.py NAME remarks.txt
import collections
import re
import sys

CLASSES = [
    ('vectorized', r'vectorized loop'),
    ('strict floating sum (cannot reorder)', r'cannot prove it is safe to reorder floating-point'),
    ('not countable (early exit, while)', r'could not determine number of loop iterations|loop control flow is not understood|Cannot vectorize early exit|early exit'),
    ('value carried out of the loop (compaction, CRC, recurrences)', r'could not be identified as reduction is used outside'),
    ('memory dependence (prefix sums, histograms)', r'unsafe dependent memory operations|cannot identify array bounds|Unsafe indirect'),
    ('call in the loop', r'call instruction cannot be vectorized|library call cannot be vectorized'),
    ('cost model says no', r'cost-model indicates that vectorization is not beneficial'),
    ('other', r'.'),
]
name, path = sys.argv[1], sys.argv[2]
first = {}
for line in open(path, errors='replace'):
    m = re.match(r'(.*?):(\d+):(\d+): remark: (.*)', line)
    if not m or 'interleav' in m.group(4) and 'vectorized loop' not in m.group(4):
        continue
    key = (m.group(1), m.group(2), m.group(3))
    reason = m.group(4)
    if reason.startswith('loop not vectorized') and ':' not in reason.replace('loop not vectorized', '', 1)[:2] and key in first:
        continue
    for label, pattern in CLASSES:
        if re.search(pattern, reason):
            if key not in first or first[key] == 'other':
                first[key] = label
            break
counts = collections.Counter(first.values())
print(f'{name}: {len(first)} loops with a remark')
for label, _ in CLASSES:
    print(f'  {counts.get(label, 0):6d}  {label}')
