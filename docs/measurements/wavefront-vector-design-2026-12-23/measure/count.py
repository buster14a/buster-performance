# count.py IN.s OUT.s: counts how often clang's wide spills and reloads run, by width, without touching a flag or a live register.
import re,sys
n=[0,0]; out=[]
for l in open(sys.argv[1]).read().split('\n'):
    out.append(l); m=re.search(r'# (32|64)-byte (Folded )?(Spill|Reload)',l)
    if m:
        k=0 if m.group(1)=='32' else 1; n[k]+=1
        out+=['\tmovq\t%rax, spill_save(%rip)','\tmovq\tspill_counts+%d(%%rip), %%rax'%(8*k),'\tleaq\t1(%rax), %rax','\tmovq\t%%rax, spill_counts+%d(%%rip)'%(8*k),'\tmovq\tspill_save(%rip), %rax']
open(sys.argv[2],'w').write('\n'.join(out)); print('sites: 32-byte',n[0],'64-byte',n[1])
