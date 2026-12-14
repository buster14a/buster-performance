#!/usr/bin/env python3
"""Emit reproducible #line-mapped code and an independent source-row manifest."""
import argparse
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument("size", type=int)
parser.add_argument("output", type=Path)
parser.add_argument("manifest", type=Path)
args = parser.parse_args()
size = args.size
assert size >= 2 and not size & (size - 1)
source = ["unsigned mapped(unsigned v) {\n"]
rows = []
for visit in range(3):
    for i in range(size):
        index = (i * (1, 289, 787)[visit] + (0, 3, 11)[visit]) & (size - 1)
        name = f"generated/fragment-{index:05d}.inc"
        line = 3 * index + visit + 10
        source.append(f'#line {line} "{name}"\n    v = v * 33u + __LINE__;\n')
        rows.append(f"{name}\t{line}\n")
source.append('#line 1 "mapping-end.inc"\n  return v;\n}\n')
args.output.write_text("".join(source))
args.manifest.write_text("".join(rows))
