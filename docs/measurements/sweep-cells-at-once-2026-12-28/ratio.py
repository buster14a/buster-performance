import re,sys,glob,os,collections as C
med=lambda v:sorted(v)[len(v)//2]
def ratio(path):
    D=C.defaultdict(list); n=0
    for l in open(path):
        if not l.startswith('sample'): continue
        f=dict(x.split('=') for x in l.split()[1:])
        if f['state']!='self' or int(f['round'])==0: continue
        D[f['label'],f['copy']].append(int(f['wall_ns'])); n=max(n,int(f['round']))
    s=lambda lab:sum(med(v) for (l,c),v in D.items() if l in lab)
    if not D: return None
    return s(('head','head-again'))/s(('main','main-again')), s(('main-again',))/s(('main',)), n, s(('main',))
def load(d): 
    return {os.path.basename(p)[:-4]:r for p in glob.glob(d+'/*.raw') if (r:=ratio(p))}
if __name__=='__main__':
    a=load(sys.argv[1]); b=load(sys.argv[2]) if len(sys.argv)>2 else None
    import statistics as S
    if b is None:
        v=[r[0]-1 for r in a.values()]; print(len(v),'cells: mean %+.3f%% sd %.3f%% worst %+.3f%% / %+.3f%%, control sd %.3f%%, rounds mean %.1f'%(100*S.mean(v),100*S.pstdev(v),100*max(v),100*min(v),100*S.pstdev([r[1] for r in a.values()]),S.mean(r[2] for r in a.values())))
    else:
        k=sorted(set(a)&set(b)); d=[a[x][0]-b[x][0] for x in k]
        print(len(k),'cells in both: difference mean %+.3f%% sd %.3f%% max |%.3f%%|; time of main x%.3f; rounds %.1f vs %.1f'%(100*S.mean(d),100*S.pstdev(d),100*max(map(abs,d)),S.mean(b[x][3]/a[x][3] for x in k),S.mean(a[x][2] for x in k),S.mean(b[x][2] for x in k)))
        for c in sorted({x.split('-')[1] for x in k}):
            e=[x for x in k if x.endswith('-'+c)]
            print('  %-9s worst %.4f -> %.4f   mean %.4f -> %.4f'%(c,max(a[x][0] for x in e),max(b[x][0] for x in e),S.mean(a[x][0] for x in e),S.mean(b[x][0] for x in e)))
