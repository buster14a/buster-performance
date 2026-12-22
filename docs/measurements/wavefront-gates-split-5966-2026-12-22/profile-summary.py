import sys,collections
gate='build';rows=[]
for l in open(sys.argv[1],errors='replace'):
    if l.startswith('==> GATE') and '...' in l: gate=l.split('[')[1].split(']')[0]
    if l.startswith('PROF'):
        a=l.rstrip('\n').split('\t'); rows.append((gate,float(a[1]),float(a[2]),float(a[3]),*a[4:]))
def opt(r): 
    s=' '.join(r[4:]); return any(w in s for w in('wf_opt','_opt_','opt_','b1_','b2_','wfir','wf-opt','enc','replay','corpus_check','mops')) 
t=collections.defaultdict(lambda:[0,0])
for r in rows: t[r[0] if not r[5].startswith('build_') else 'BUILD-'+r[0]][opt(r)]+=r[3]
for k,v in t.items(): print('%-14s main %.1f opt %.1f'%(k,*v))
for r in sorted(rows,key=lambda r:-r[3]):
    if r[3]>0.7 and not r[5].startswith('build_') or r[5].startswith('build_') and r[4]=='clang' and r[3]>.7: print('%-6s %.1f-%.1f cpu %.2f %s'%(r[0],r[1],r[2],r[3],' '.join(r[4:])[:110]))
