#!/usr/bin/env python3
# Classify source spellings only. No expansion or header inference.
from pathlib import Path
import hashlib,sys
units=Path(sys.argv[1])/"c-testsuite/tests/single-exec"
h=hashlib.sha256()
print("unit\tbytes\tsha256\tliteral_include")
for path in sorted(units.glob("*.c")):
    b=path.read_bytes()
    h.update(f"{path.name}\t{len(b)}\n".encode()+b)
    print(path.name,len(b),hashlib.sha256(b).hexdigest(),int(b"#include" in b),sep="\t")
assert h.hexdigest()=="c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948"
