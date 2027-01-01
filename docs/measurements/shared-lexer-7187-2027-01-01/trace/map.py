#!/usr/bin/env python3
# Index executed PC ranges from GNU nm's ordered symbol table. Only write functions that ran.
import bisect, re, subprocess, sys
from pathlib import Path
bins,raw,dest = map(Path,sys.argv[1:])
dest.mkdir(parents=True,exist_ok=True)
for path in sorted(raw.glob("*.pcs")):
    binary=bins/path.stem/"p2112"/"buster-cc"
    nm=subprocess.check_output(["nm","-nS","--defined-only",str(binary)],text=True)
    symbols={}
    for line in nm.splitlines():
        fields=line.split()
        if len(fields) not in (3,4) or fields[-2] not in ("t","T","W","i","I"): continue
        pc=int(fields[0],16)
        n=int(fields[1],16) if len(fields)==4 else 0
        # Prefer the largest containing code range for aliases.
        if pc not in symbols or n > symbols[pc][0]:
            symbols[pc]=(n,fields[-1])
    # Linker stubs have section extents but no symbol. Use their actual section boundaries.
    sections=subprocess.check_output(["objdump","-h",str(binary)],text=True)
    for line in sections.splitlines():
        fields=line.split()
        if len(fields)>4 and fields[1] in (".iplt",".plt",".init",".fini"):
            symbols[int(fields[3],16)]=(int(fields[2],16),fields[1])
    starts=sorted(symbols)
    used={}
    unknown=0
    for line in path.read_text().splitlines():
        address,count=line.split("\t")
        address=int(address,16)
        i=bisect.bisect_right(starts,address)-1
        assert i>=0
        start=starts[i]
        n,name=symbols[start]
        if n==0:
            assert name in ("register_tm_clones","frame_dummy"),(name,hex(address))
            n=starts[i+1]-start
            unknown+=1
        assert start<=address<start+n,(hex(address),name,n)
        used[start]=(n,name)
    assert unknown in (0,19),(path,unknown)
    with (dest/(path.stem+".ranges")).open("w") as out:
        for start,(size,name) in sorted(used.items()):
            print(f"{start:x}",size,name,sep="\t",file=out)
    print(path.stem,len(used),"ranges, PCs in unsized CRT helpers",unknown)
