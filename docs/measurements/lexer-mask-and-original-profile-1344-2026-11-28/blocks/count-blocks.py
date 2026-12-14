import collections
import re
import subprocess
from pathlib import Path
from sys import argv

root=Path(__file__).resolve().parent
widths={}
for line in subprocess.check_output(['readelf','-sW',str(root/'profile.o')],text=True).splitlines():
    m=re.match(r'\s*\d+: ([\da-f]+)\s+(\d+) FUNC\s+\w+\s+\w+\s+\d+ (\S+)',line)
    if m: widths[m[3]]=(int(m[1],16),int(m[2]))
base=next(int(l.split()[0],16) for l in (root/'symbols.txt').read_text().splitlines() if l.endswith(' historical_tokenize'))-widths['historical_tokenize'][0]
functions={base+start:(name,size) for name,(start,size) in widths.items()}
dis={}
for line in (root/'unit-assembly.txt').read_text().splitlines():
    m=re.match(r'^\s*([0-9a-f]+):\s+(\S+)(?:\s+(.*))?',line)
    if m: dis[int(m[1],16)]=(m[2],(m[3] or '').split('#',1)[0].strip())

freqs={}
source={}
blockname={}
for section in (root/(argv[1] if len(argv)>1 else 'complete-profile.log')).read_text().split('Binary Function "')[1:]:
    address=int(re.search(r'^  Address\s+: (0x\w+)',section,re.M)[1],16)
    if address not in functions:continue
    symbol,size=functions[address]
    blocks={}
    for m in re.finditer(r'^(\.\w+) \(\d+ instructions?, align[^\n]*\)\n(.*?)(?=^\.\w+ \(\d+ instructions?, align|^DWARF CFI Instructions:|\Z)',section,re.M|re.S):
        name,body=m.groups()
        count=re.search(r'^  Exec Count : (\d+|<unknown>)',body,re.M)
        instructions=[]
        for row in re.finditer(r'^    ([0-9a-f]{8}):\s+([^\s]+)',body,re.M):
            if not row[2].startswith('!'):
                ip=address+int(row[1],16)
                if ip in dis and ip not in instructions:instructions.append(ip)
        edges=[]
        for succ in re.findall(r'^  Successors: (.*)',body,re.M):
            edges.extend((key,int(value)) for key,value in re.findall(r'(\.\w+) \(mispreds: \d+, count: (\d+)\)',succ))
        blocks[name]=(int(count[1]) if count and count[1].isdigit() else 0,instructions,edges)
    incoming=collections.Counter()
    for _,_,edges in blocks.values():
        for key,val in edges:incoming[key]+=val
    for label,(observed,ins,edges) in blocks.items():
        count=max(observed,incoming[label],sum(v for k,v in edges))
        if count:
            for ip in ins:
                if ip in freqs and freqs[ip]!=count: raise RuntimeError((symbol,hex(ip),freqs[ip],count))
                freqs[ip]=count;source[ip]=symbol;blockname[ip]=label
with (root/(argv[2] if len(argv)>2 else 'instruction-counts.tsv')).open('w') as out:
    out.write('ip\tsymbol\tblock\tcount\tassembly\n')
    for ip,count in sorted(freqs.items()):
        out.write(f'{ip:x}\t{source[ip]}\t{blockname[ip]}\t{count}\t{" ".join(dis[ip])}\n')
by=collections.Counter()
for ip,count in freqs.items():by[source[ip]]+=count
print('total',sum(freqs.values()),'per byte',sum(freqs.values())/41529578)
print(by.most_common(8))
