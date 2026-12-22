#!/usr/bin/env python3
# mkreadme.py: puts the generated tables into the page
import re,statistics as st,collections
import os; D=os.environ['WORK'].rstrip('/')+'/'; R=D+'res/'; med=st.median
S={}
for f in ('tables.md','stage.md','classes.md','checks.md'):
    for part in open(D+f).read().split('@@')[1:]:
        n,b=part.split('\n',1); S[n.strip()]=b.strip()
# wall times
w=[]
for k in ('wall1','wall2'):
    for l in open(R+'r2.%s.txt'%k):
        m=re.match(r'(.+?)\s+\| cpu.*med=\s*([\d.]+) ms \(min=\s*([\d.]+) max=\s*([\d.]+)\)',l)
        if m: w.append((m.group(1),float(m.group(2)),float(m.group(3)),float(m.group(4))))
W={n:v for n,v,_,_ in w}; o5=9.137 # wallo: mean of four copies' medians
S['WALL']='| | ms | lowest and highest | over ours |\n| --- | ---: | ---: | ---: |\n'+'\n'.join('| %s | %s | %s to %s | %s |'%(n.replace('ours','**`buster-wf-opt`**').replace(' x86-64',', x86-64').replace(' znver5',', znver5'),'{:,.1f}'.format(v),'{:,.1f}'.format(a),'{:,.1f}'.format(b),'%.0fx'%(v/W['ours -O2 '+n.split()[-1]]) if 'clang' in n else '') for n,v,a,b in w)+'\n\nIn a separate paired run with four copies of each driver, `buster-wf-cc` takes 9.14 ms and `buster-wf-opt -O2` 45.9 ms (x86-64) and 45.7 ms (znver5), so the optimizing driver takes 5.0 times `-O0`.'
# kernel
c=collections.defaultdict(list); syms=[]; ips=[]
for l in open(R+'r2.kern.txt'):
    f=l.split()
    if l.startswith('# kernel'): p,r,n=int(f[4]),int(f[6]),int(f[8])
    elif f[0]=='cost': c[f[1]].append([int(x) for x in f[3:8]])
    elif f[0]=='ip': ips.append((int(f[1],16),int(f[2])))
m=lambda a,i: med(x[i] for x in c[a]); u,k,ins,mis,flt=[m('opt',i) for i in range(5)]; cu,ck,_,_,cf=[m('cc',i) for i in range(5)]
import bisect
KS=sorted((int(a[0],16),a[2]) for a in (l.split() for l in open(R+'kallsyms')) if a[1] in 'tTwW'); KA=[a for a,_ in KS]; sc=collections.Counter()
for ip,n1 in ips: sc[KS[bisect.bisect_right(KA,ip)-1][1]]+=n1
syms=[(n1,x) for x,n1 in sc.most_common()]
g=collections.Counter()
for n1,s in syms:
    q='clearing pages' if re.search(r'clear_(page|huge)|folio_zero|clear_contig|clear_user',s) else 'page faults and page tables' if re.search(r'fault|pte|pmd|pgtable|vma|mas_|mt_|rmap|lru|folio|memcg|cgroup|charge|alloc_pages|rmqueue|get_page|zap|unmap|free_unref|free_pages|tlb|mmap|page_counter|__free|release_pages',s) else 'output file and reads' if re.search(r'write|read|shmem|copy_(from|to)|iov|filemap|xas_|truncate|btrfs|ext4',s) else 'the rest'; g[q]+=n1
t=sum(g.values()); K=k/1e6
S['KERNEL']='**Kernel:** %.1f M cycles for `buster-wf-opt -O2` (%d page faults) and %.1f M for `buster-wf-cc` (%d). By the kernel function sampled: %s. Part of it is a fixed cost:\n\n%s'%(K,flt,ck/1e6,cf,', '.join('%s %.0f%%'%(a,100*b/t) for a,b in g.most_common()),S.pop('TINY'))+'\n\nBoth come from huge pages. The driver reserves five arenas, and each array in them has its full size from the start, so most arrays begin in a page of their own.\n`sqlite3.c` touches 36 pages of 2 MB there, and one small function 15 (`results/arena-pages.txt`, counted in the container). At 0.44 M cycles to clear a page, that is 16 M of the 24.3 M.'
S['KTOP']='; '.join('%s %.0f%%'%(s,100*n1/t) for n1,s in syms[:8])
if __name__=='__main__':
    print('user %.1f M kernel %.1f M insns %.1f M misp %.2f M; cc %.1f M %.1f M'%(u/1e6,K,ins/1e6,mis/1e6,cu/1e6,ck/1e6)); print(S['KTOP']); print(S['WALL']); print(S['KERNEL'][:400])
    import sys
    if len(sys.argv)>1:
        t=open(sys.argv[1]).read()
        for n,b in S.items(): t=t.replace('@@%s@@'%n,b)
        left=re.findall(r'@@\w+@@',t); print('left:',left); open(sys.argv[2],'w').write(t)
