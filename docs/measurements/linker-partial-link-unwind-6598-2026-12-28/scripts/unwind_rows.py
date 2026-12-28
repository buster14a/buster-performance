# unwind_rows.py DIRECT EXE...: compares, for every function by name, the unwind rows that readelf decodes for the FDEs in each
# executable's .eh_frame_hdr table with those of DIRECT. Prints how many functions have no entry and how many have other rows.
import subprocess,sys,re,struct
def load(p):
    f=open(p,'rb').read()
    sec={}
    for l in subprocess.run(['readelf','-SW',p],capture_output=True,text=True).stdout.splitlines():
        m=re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)',l)
        if m: sec[m[1]]=(int(m[2],16),int(m[3],16),int(m[4],16))
    a,o,n=sec['.eh_frame_hdr']; count=struct.unpack_from('<I',f,o+8)[0]
    table={ (a+struct.unpack_from('<i',f,o+12+8*i)[0])&(2**64-1) for i in range(count)}
    syms={}
    for l in subprocess.run(['readelf','-sW',p],capture_output=True,text=True).stdout.splitlines():
        t=l.split()
        if len(t)>=8 and t[3]=='FUNC' and t[6]!='UND': syms.setdefault(int(t[1],16),set()).add(t[7])
    rows={}; cur=None
    out=subprocess.run(['readelf','--debug-dump=frames-interp',p],capture_output=True,text=True).stdout
    hdr=''
    for l in out.splitlines():
        m=re.search(r'FDE cie=\S+ pc=([0-9a-f]+)\.\.([0-9a-f]+)',l)
        if m: cur=int(m[1],16); rows[cur]=[('len',int(m[2],16)-cur)]; continue
        if ' CIE ' in l: cur=None; continue
        if cur is None: continue
        t=l.split()
        if t and t[0]=='LOC': hdr=tuple(t[1:]); continue
        if t and re.fullmatch('[0-9a-f]{16}',t[0]): rows[cur].append((int(t[0],16)-cur,tuple(zip(hdr,t[1:]))))
    named={}
    for pc,r in rows.items():
        if pc in table:
            for n in syms.get(pc,{'?%x'%pc}): named.setdefault(n,[]).append(r)
    return count,len(rows),named
a=load(sys.argv[1])
for p in sys.argv[2:]:
    b=load(p); miss=[n for n in a[2] if n[0]!='?' and n not in b[2]]; diff=[n for n in a[2] if n[0]!='?' and n in b[2] and sorted(map(str,a[2][n]))!=sorted(map(str,b[2][n]))]
    print(f'{p}: FDEs in the file {b[1]}, in the header {b[0]} (direct {a[0]}); functions without an entry {len(miss)}, with other rows {len(diff)}')
