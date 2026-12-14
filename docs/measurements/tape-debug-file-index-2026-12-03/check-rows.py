#!/usr/bin/env python3
"""Verify the ordered DWARF file/line pairs against the generated source map."""
import re
import sys
from pathlib import Path

dump = Path(sys.argv[1]).read_text()
manifest = Path(sys.argv[2]).read_text().splitlines()
names = {int(i): name for i, name in re.findall(r'file_names\[\s*(\d+)\]:\s+name: "([^"]*)"', dump)}
rows = []
for line in dump.splitlines():
    match = re.match(r'^0x[0-9a-f]+\s+(\d+)\s+\d+\s+(\d+)\s', line)
    if match:
        source_line, source_file = map(int, match.groups())
        name = names[source_file]
        if name.startswith("generated/"):
            rows.append(f"{name}\t{source_line}")
if rows != manifest:
    raise SystemExit(f"DWARF/source-map mismatch: {len(rows)} rows, expected {len(manifest)}")
assert len(set(names.values())) == len(names)
print(f"{len(manifest)} ordered file/line pairs, {len(names)} file rows")
