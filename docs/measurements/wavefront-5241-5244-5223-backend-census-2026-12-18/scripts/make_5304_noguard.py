#!/usr/bin/env python3
"""Generate c_5304_noguard: packed inl_data (16-dword align + 4-slot guard) AND kind 64B-guard removed (64B start align + 4B zero sentinel)."""
import os, shutil, sys

src_packed = sys.argv[1]
dst = sys.argv[2]
if os.path.exists(dst):
    shutil.rmtree(dst)
shutil.copytree(src_packed, dst)

lp = os.path.join(dst, "src/buster/compiler/c_wavefront_lower.c")
s = open(lp).read()
old = """        toff = (toff + 63u) & ~63u;
        memset(eng->inl_kind + toff + tok_count, 0, BUSTER_WF_TILE_PAD);
        eng->inl_tok_used = toff + tok_count + BUSTER_WF_TILE_PAD;"""
new = """        toff = (toff + 63u) & ~63u;
        memset(eng->inl_kind + toff + tok_count, 0, 4u);
        eng->inl_tok_used = toff + tok_count + 4u;"""
assert old in s, "old kind guard not found"
s = s.replace(old, new, 1)
open(lp, "w").write(s)
print("c_5304_noguard generated OK")
