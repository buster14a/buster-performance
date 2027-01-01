#!/usr/bin/env python3
"""Check all mapped bytes in the original-order control and the shifted probe at every pad."""
from pathlib import Path
import struct,sys,subprocess
if not __debug__:raise RuntimeError('Run without -O')
root=Path(sys.argv[1])
def ph(binary):
    off=struct.unpack_from("<Q",binary,32)[0]
    entry,n=struct.unpack_from("<HH",binary,54)
    return [struct.unpack_from("<IIQQQQQQ",binary,off+i*entry) for i in range(n)]
def symbols(path,renamed,swap):
    listing=subprocess.check_output(["nm","-nS","--defined-only",path],text=True).splitlines()
    lo,dup=(0x4203c0,0x410880) if swap else (0x410880,0x4203c0)
    private="wf_pp_alt_tok" if renamed else "wf_pp_dup_tok"
    want=[f"{lo:016x} 0000000000000080 r wf_ascii_lut_lo",
          f"{dup:016x} 0000000000000080 r wf_pp_dup_tok",
          f"{0x47d250:016x} 0000000000000080 r {private}"]
    names={"wf_ascii_lut_lo","wf_pp_dup_tok","wf_pp_alt_tok"}
    assert sorted(s for s in listing if s.split()[-1] in names)==sorted(want),path
    assert lo%64==dup%64==0
    return [s for s in listing if s not in want]
print("pad\tpc\tcode\taddress_kind\toriginal\tprobe")
for p in (0,528,1056,1584,2112,2640,3168,3696):
    a=root/f"packed/p{p}/buster-cc"
    b=root/f"shifted/p{p}/buster-cc"
    c=root/f"shifted/p{p}/repeat"
    data=bytearray(a.read_bytes())
    shifted=b.read_bytes()
    reference=c.read_bytes()
    assert len(shifted)==len(data)
    assert ph(data)==ph(reference)==ph(shifted)
    mapped=[slice(o,o+n) for t,_,o,_,_,n,_,_ in ph(data) if t==1]
    assert all(data[r]==reference[r] for r in mapped)
    assert symbols(a,False,False)==symbols(c,True,False)==symbols(b,True,True)
    base=0x400000
    assert all(va-o==base for t,_,o,va,*_ in ph(data) if t==1)
    executable,=[slice(o,o+n) for t,flags,o,_,_,n,_,_ in ph(data) if t==1 and flags==5]
    assert data[:64]==reference[:64]==shifted[:64]
    assert sum(x!=y for x,y in zip(data[executable],shifted[executable]))==18
    x,y=0x410880,0x4203c0
    low=slice(x-base,x-base+128)
    high=slice(y-base,y-base+128)
    assert sum(x!=y for x,y in zip(data[low],data[high]))==115
    data[low],data[high]=data[high],data[low]
    # The instructions have fixed opcodes and four-byte displacements. Verify the complete
    # expected load image so no neighboring instruction, data or other operand can drift.
    uses=0
    for opcode,count,kind,old,new in (
        ("62 71 fd 48 6f a0",1,"abs",x,y),
        ("62 71 fd 48 6f a2",1,"abs",x,y),
        ("62 71 fd 48 6f a6",1,"abs",x,y),
        ("0f b6 87",1,"abs",y,x),
        ("0f b6 88",1,"abs",y,x),
        ("62 71 fd 48 6f 0d",1,"rip",x,y)
    ):
        seq=bytes.fromhex(opcode)
        got=0
        pos=executable.start
        while True:
            pos=data.find(seq,pos,executable.stop)
            if pos<0:break
            j=pos+len(seq)
            assert executable.start<=pos and j+4<=executable.stop
            anchor=base+j+4 if kind=="rip" else 0
            if struct.unpack_from("<i",data,j)[0]+anchor==old:
                struct.pack_into("<i",data,j,new-anchor)
                print(p,hex(pos+base),seq.hex(),kind,hex(old),hex(new),sep="\t")
                got+=1
                uses+=1
            pos+=1
        assert got==count,(p,opcode,got,count)
    assert uses==6 and all(shifted[r]==data[r] for r in mapped),p
