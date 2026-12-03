import hashlib
import os
from pathlib import Path
import re
import subprocess
import sys
from collections import Counter
root=Path(sys.argv[1])
print("unit\tside\tfile_bytes\ttext_bytes\tinstructions_except_int3\tlea_r11\tsha256")
for n in ["library","library-avx2","library-avx512","bitmap16","bitmap32","bitmap64","offsets","sqlite"]:
    for side in ["base","head"]:
        f=root/f"{n}-{side}.o"
        file=f.read_bytes()
        sections=subprocess.check_output(["size","-A",str(f)],text=True)
        ts=int(re.search(r'^\.text\s+(\d+)',sections,re.M)[1])
        dump=subprocess.check_output(["objdump","-d","-M","intel","--no-show-raw-insn",str(f)],text=True)
        lines=[l.split(":",1)[1].strip() for l in dump.splitlines() if re.match(r'^\s*[0-9a-f]+:\s+\S',l)]
        ins=sum(not l.startswith("int3") for l in lines)
        leas=sum(bool(re.match(r'lea\s+r11,',l)) for l in lines)
        print(n,side,len(file),ts,ins,leas,hashlib.sha256(file).hexdigest(),sep="\t")
