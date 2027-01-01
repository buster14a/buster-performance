#!/usr/bin/env python3
"""Read PT_LOAD boundaries from the exact unstripped static executables."""
from pathlib import Path
import hashlib,subprocess,sys
print("arm\tsha256\tstart\tend\tpermissions")
for arm in ("cc","opt","embed2","lazy","twin","lean","order","packed","pool","paired","seat"):
    path=Path(sys.argv[1])/arm/"p0/buster-cc"
    h=hashlib.sha256(path.read_bytes()).hexdigest()
    for line in subprocess.check_output(["readelf","-Wl",path],text=True).splitlines():
        p=line.split()
        if p and p[0]=="LOAD":
            start=int(p[2],16)
            print(arm,h,hex(start),hex(start+int(p[5],16)),"".join(p[6:-1]),sep="\t")
