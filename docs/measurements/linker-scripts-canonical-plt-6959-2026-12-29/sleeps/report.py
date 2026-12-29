import re,collections
def load(w):
    c=collections.Counter(); tot=0; fn=collections.Counter()
    for b in open('/tmp/cs/'+w).read().split('\n\n'):
        l=[x for x in b.split('\n') if x.strip()]
        if not l: continue
        comm=l[0].strip().split()[0]; f=[re.sub(r'\s*\(.*','',x.strip().split(' ',1)[1]) if ' ' in x.strip() else x.strip() for x in l[1:]]
        if not comm.startswith('ld3'): continue
        tot+=1; s=' '.join(f)
        user=next((x for x in f if re.match(r'(foreign_|executable_|link_|lane_|main|elf|hash|sha|_start|arena)',x)),'?')
        k=('page fault on code/file: folio_wait' if 'folio_wait_bit' in s and 'fault' in s else 'other fault' if 'exc_page_fault' in s else 'futex' if 'futex_wait' in s else 'munmap/mmap/exit' if re.search('exit|munmap|mmap',s) else 'preempted/irq' if re.search('irq|resched',s) else 'syscall other')
        c[k]+=1; fn[k,user]+=1
    return tot,c,fn
R={w:load(w) for w in('base','head')}
for w in R: print(w,'%.1f a link'%(R[w][0]/60))
for k in sorted(set(R['base'][1])|set(R['head'][1])): print(f'{k:40} base {R["base"][1][k]/60:6.2f}  head {R["head"][1][k]/60:6.2f}')
d={k:(R['head'][2][k]-R['base'][2][k])/60 for k in set(R['base'][2])|set(R['head'][2])}
print('largest changes:'); [print(f'{v:+6.2f}  {k}') for k,v in sorted(d.items(),key=lambda x:-abs(x[1]))[:16]]
print('--- kernel path of the faults')
for w in('base','head'):
    p=collections.Counter()
    for b in open('/tmp/cs/'+w).read().split('\n\n'):
        l=[x for x in b.split('\n') if x.strip()]
        if not l or not l[0].startswith('ld3') or 'exc_page_fault' not in b: continue
        f=[x.strip().split(' ',1)[1] for x in l[1:] if ' ' in x.strip()]; i=[k for k,x in enumerate(f) if 'exc_page_fault' in x][-1]
        ker=[x for x in f[:i] if re.search('folio|filemap|lock|do_|fault|page|rwsem|down|thp|anon',x)][:5]; p[' < '.join(ker), f[i+1] if i+1<len(f) else '?']+=1
    print(w); [print(f'  {v/60:6.2f} {k[1]:36} {k[0][:150]}') for k,v in p.most_common(11)]
