#!/usr/bin/env python3
# split.py ANNOTATE...: executable_count's samples before and from its fixups' loop (the atoms' loop is before), as
# shares of the function's, with the function's sample count.
import re, sys
for path in sys.argv[1:]:
    samples = None; before = 0.0; after = 0.0; seen = False
    for line in open(path, errors='replace'):
        m = re.search(r'\((\d+) samples', line)
        if m and samples is None:
            samples = int(m.group(1))
        if 'const LinkFixups* fixups = &link->fixups;' in line:
            seen = True
        m = re.match(r'\s*([\d.]+) :\s+[0-9a-f]+:', line)
        if m:
            if seen: after += float(m.group(1))
            else: before += float(m.group(1))
    print(f'{path}: {samples} samples; atoms {before:.2f}% ({samples * before / 100:.0f}), fixups and after {after:.2f}% ({samples * after / 100:.0f})')
