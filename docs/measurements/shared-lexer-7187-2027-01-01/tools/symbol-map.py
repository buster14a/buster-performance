#!/usr/bin/env python3
"""Check every IR-attributed lexer definition, including internal-linkage names and suffixes."""
import collections,re,subprocess,sys
from pathlib import Path
bins=Path(sys.argv[1])
rows=(Path(__file__).resolve().parents[1]/"checks/ir-owners.txt").read_text().splitlines()[6:-1]
defs={n:f for f,line,n,owner,user in (s.split() for s in rows)}
assert len(defs)==210

def canon(name):
    m=re.match(r'_ZL(\d+)(.*)',name)
    if m:
        return m[2][:int(m[1])]
    return name.split('.')[0]

def counts(path):
    names=collections.Counter()
    for line in subprocess.check_output(["nm","--defined-only",str(bins/path)],text=True).splitlines():
        p=line.split()
        if len(p)<3 or p[-2] not in ("T","t","W","w"):continue
        n=canon(p[-1])
        if n in defs:names[n]+=1
    return names

prior=counts("embed2/p0/buster-cc")
owner=counts("packed/p0/cc.o")
user=counts("packed/p0/optimizer.o")
pads=["0","528","1056","1584","2112","2640","3168","3696"]
final={p:counts(f"packed/p{p}/buster-cc") for p in pads}
assert not user and len(owner)==132 and all(v==1 for v in owner.values())
assert all(defs[n]=="lex.c" for n in owner)
assert all(s==owner for s in final.values())
assert all(prior[n]==2 and owner[n]==1 for n in ("wf_lex_tile","wf_lex_tile_core","wf_handle_directive","wf_warp_inactive_if"))
print("source","function","embed2","owner","user",*(f"p{p}" for p in pads),sep="\t")
for n in sorted(defs):
    print(defs[n],n,prior[n],owner[n],user[n],*(s[n] for s in final.values()),sep="\t")
