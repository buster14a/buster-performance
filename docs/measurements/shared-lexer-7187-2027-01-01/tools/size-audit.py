#!/usr/bin/env python3
# Pad zero section sizes plus the addresses used in the placement and cold-page diagnosis.
import hashlib,re,sys,subprocess
from pathlib import Path
bins=Path(sys.argv[1])
print("arm sha256 file exec_sum text rodata lexer_ro dormant_ro bss cores hot4_bytes entry_pc tile_pc core_pc below_end front_start opts".replace(" ","\t"))
for arm in ("cc","base","opt","embed","embed2","eager","lazy","first","full","placed","twin","lean","order","packed","pool","paired","seat","shifted"):
    path=bins/arm/"p0/buster-cc"
    sections={}
    syms={}
    n=0
    for line in subprocess.check_output(["readelf","-WS",path],text=True).splitlines():
        p=re.match(r"^\s*\[\s*\d+\]\s+(\.\S+)\s+\S+\s+\w+\s+\w+\s+(\w+)\s+\w+\s+([A-Za-z]+)\s",line)
        if p:
            name,length,flags=p.groups()
            length=int(length,16)
            if "X" in flags:
                n+=length
            sections[name]=length
    for line in subprocess.check_output(["nm","-nS","--defined-only",path],text=True).splitlines():
        f=line.split()
        if len(f)==4:
            syms[f[3]]=(int(f[0],16),int(f[1],16))
    def loc(name):
        return hex(syms[name][0]) if name in syms else "-"
    below=syms.get("wf_cc_below")
    end=hex(sum(below)) if below else "-"
    assert end==loc("wf_cc_front")
    cores=sum(x=="wf_lex_tile_core" or x.startswith("_ZL16wf_lex_tile_coreP") for x in syms)
    hot4=sum(syms[x][1] for x in ("wf_lex_tile","wf_lex_tile_core","wf_handle_directive","wf_warp_inactive_if") if x in syms)
    print(arm,hashlib.sha256(path.read_bytes()).hexdigest(),path.stat().st_size,n,
          *(sections.get(k,0) for k in (".text",".rodata",".lexer_ro",".dormant_ro",".bss")),
          cores,hot4,loc("wf_cc_start"),loc("wf_lex_tile"),loc("wf_lex_tile_core"),end,loc("wf_cc_front"),loc("wf_opt_driver_main"),sep="\t")
