#!/usr/bin/env python3
# sites.py MAIN.tsv OUT: for each error lost without the first lowering, the calls that led to it in -O0's lowering
import sys,subprocess,os,re,tempfile,concurrent.futures as cf
S=__import__('os').environ['WORK']
src=open(S+'/tools/checks.py').read(); a=src.index('units=[]'); b=src.index('drv=['); ns={'S':S}; exec('import glob,re,os\nS=%r\n'%S+src[a:b].replace("__import__('os').environ.get('ONLY')",'None'),ns); units=dict(ns['units'])
rows=[l.rstrip('\n').split('\t') for l in open(sys.argv[1])][1:]
ref=lambda x: x.startswith('1/no')
lost=[r for r in rows if ref(r[2]) and not ref(r[4])]
def one(r):
    with tempfile.TemporaryDirectory(dir=S) as d:
        c=os.path.join(d,'t.c'); open(c,'w').write(units[r[0]]+'\n')
        p=subprocess.run(['gdb','-batch','-nx','-ex','set pagination off','-ex','set debuginfod enabled off','-ex','break wf_fail_cold','-ex','run','-ex','bt 40','--args',S+'/bin/dbg/wf-cc','-c',c,'-o',os.path.join(d,'o.o')],capture_output=True,text=True)
    fr=[]
    for l in p.stdout.split('\n'):
        m=re.match(r'^#\d+\s+(?:0x[0-9a-f]+ in )?([A-Za-z_0-9]+) \(',l)
        if m:
            loc=re.search(r' at \S*?([A-Za-z0-9_.]+):(\d+)$',l); fr.append((m.group(1),loc.group(1)+':'+loc.group(2) if loc else ''))
    return [r[0],r[2].split('/',2)[2],r[4][:5]]+[f"{n}@{w}" for n,w in fr]
with cf.ThreadPoolExecutor(4) as ex: res=list(ex.map(one,lost))
with open(sys.argv[2],'w') as f:
    for r in res: f.write('\t'.join(r)+'\n')
print(len(res),'lost errors;',sum(len(r)<5 for r in res),'without a call chain')
