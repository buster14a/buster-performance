import hashlib
import sys
from pathlib import Path
raw=Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(raw).hexdigest()=="24c7fed1195c482faaefd5c1e7eb821c5ee1fb6de07ecdbaa64b56a99da22c08"
size=0x110000
names=("Alphabetic","ID_Continue","Uppercase","Lowercase")
sets={n:bytearray(size) for n in names}
for line in raw.decode().splitlines():
    fields=line.partition("#")[0].strip().split(";")
    if len(fields)!=2 or fields[1].strip() not in sets:
        continue
    target=sets[fields[1].strip()]
    v=fields[0].strip().split("..")
    first=int(v[0],16); last=int(v[-1],16)
    target[first:last+1]=b"\x01"*(last+1-first)
expected=bytearray(a and b and not c and not d for a,b,c,d in zip(*(sets[k] for k in names)))
def pack(bits):
    result=bytearray(size//8)
    for i,bit in enumerate(bits): result[i>>3]|=bit<<(i&7)
    return result
Path(sys.argv[2]).write_bytes(b"".join(pack(sets[k]) for k in names)+pack(expected))
print(f"{sum(expected)} of {size} Unicode code points selected")
