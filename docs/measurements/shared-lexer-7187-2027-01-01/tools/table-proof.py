#!/usr/bin/env python3
"""Verify the small relink's entire mapped read-only, executable and writable contents."""
from pathlib import Path
import struct,subprocess,sys
if not __debug__:raise RuntimeError('Run without -O')
root=Path(sys.argv[1])
a=root/"packed/p0/buster-cc"
b=root/"seat/p0/buster-cc"
c=root/"seat/repeat"
data=bytearray(a.read_bytes())
candidate=b.read_bytes()
renamed=c.read_bytes()
def segments(binary):
    off=struct.unpack_from("<Q",binary,32)[0]
    entry,n=struct.unpack_from("<HH",binary,54)
    return [struct.unpack_from("<IIQQQQQQ",binary,off+i*entry) for i in range(n)]
segs=segments(data)
assert segs==segments(renamed)==segments(candidate)
def mapped():
    for ty,_,offset,_,_,size,_,_ in segs:
        if ty==1:yield slice(offset,offset+size)
assert all(renamed[r]==data[r] for r in mapped())
base=0x400000
x,y=0x410880,0x4203c0
r1=slice(x-base,x-base+128)
r2=slice(y-base,y-base+128)
data[r1],data[r2]=data[r2],data[r1]
print("pc\taddress_kind\tpacked\tshifted\tinstruction")
for pc,size,kind,old,new in (
    (0x5441c9,10,"abs",x,y), (0x5444e6,10,"abs",x,y), (0x544aee,10,"abs",x,y),
    (0x59198a,7,"abs",y,x), (0x5964bd,7,"abs",y,x), (0x6dcb18,10,"rip",x,y)
):
    d=pc-base+size-4
    reference=0 if kind=="abs" else pc+size
    assert struct.unpack_from('<i',data,d)[0]+reference==old
    struct.pack_into('<i',data,d,new-reference)
    insn=subprocess.check_output(["objdump","-dw","-Mintel","--no-show-raw-insn","--start-address="+hex(pc),
                                  "--stop-address="+hex(pc+size),a],text=True).splitlines()[-1].strip()
    assert insn.startswith(f"{pc:x}:")
    print(hex(pc),kind,hex(old),hex(new)," ".join(insn.split()[1:]),sep="\t")
assert all(candidate[r]==data[r] for r in mapped())
