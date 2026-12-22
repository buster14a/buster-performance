import sys,subprocess,os
B=os.path.dirname(os.path.abspath(__file__)); cs=[l.strip() for l in open(B+'/all.txt')]
ST="READ LEX INTERN PP STRUCT FILE_SCOPE FUNC_BODY ENCODE ELF".split()
def load(c,u):
    p=f"{B}/out/{c}.{u}.tsv"
    if not os.path.exists(p): return None
    d={}
    for l in list(open(p))[1:]:
        f=l.rstrip('\n').split('\t'); d[f[0]]=[int(x) for x in f[1:]]
    return d
def tot(d): return [sum(v[2+i] for v in d.values())/1e6 for i in range(9)]+[sum(v[1] for v in d.values())/1e6]
def subj(c):
    s=subprocess.check_output(['git','-C','/home/user/buster','log','-1','--format=%s|%b',c],text=True).split('|')
    n=s[0].split('#')[1].split()[0] if '#' in s[0] else '?'
    return n,(s[1].strip().splitlines() or [''])[0][:78]
if __name__=='__main__':
    u=sys.argv[1]; thr=float(sys.argv[2]); prev=None
    print('commit PR  '+' '.join(f'{s[:6]:>7}' for s in ST+['TOTAL']))
    for c in cs:
        d=load(c,u)
        if d is None: print(c,'missing'); continue
        t=tot(d)
        if prev is None or c==cs[-1]: print(f'{c:9}      '+' '.join(f'{x:7.2f}' for x in t))
        if prev is not None:
            dl=[a-b for a,b in zip(t,prev)]
            if max(abs(x) for x in dl)>=thr:
                n,s=subj(c); print(f'{c:9} #{n:5}'+' '.join(f'{x:+7.2f}' if abs(x)>=.02 else '      .' for x in dl)+'  '+s)
        prev=t
