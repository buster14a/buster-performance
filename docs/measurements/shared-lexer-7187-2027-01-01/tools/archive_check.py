#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""Cross-check raw file paths, sizes, digests and Git object IDs against the archive revision."""
from pathlib import Path
import hashlib, sys
if not __debug__:
    raise RuntimeError("Run without -O")
tree,root,prefix,commit=sys.argv[1:]
index={}
for line in Path(tree).read_text().splitlines():
    meta,full=line.split("\t")
    mode,kind,blob=meta.split()
    assert full.startswith(prefix) and kind=="blob" and mode in ("100644","100755")
    index[full[len(prefix):]]=blob
hashes={}
for line in Path("RAW.sha256").read_text().splitlines():
    digest,file=line.split("  ",1)
    assert file not in hashes and len(digest)==64
    hashes[file]=digest
seen=set()
total=0
for line in Path("ARCHIVED.tsv").read_text().splitlines():
    if line.startswith("#"):continue
    file,length,blob,sha=line.split("\t")
    assert sha==commit and index[file]==blob and file not in seen
    raw=(Path(root)/file).read_bytes()
    assert len(raw)==int(length)
    assert hashlib.sha256(raw).hexdigest()==hashes[file]
    assert hashlib.sha1(f"blob {length}\0".encode()+raw).hexdigest()==blob
    seen.add(file)
    total+=len(raw)
assert seen==set(hashes) and seen
print("Verified",len(seen),"archived files,",total,"bytes at",commit)
