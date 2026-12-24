# musl.py CORPUS: the 1,336 units that wf_gates' musl gate takes, in its order
import os,sys
r=sys.argv[1]+'/libc/musl/src'; seen=set()
for sub in ('x86_64',''):
    for d in sorted(x for x in os.listdir(r) if os.path.isdir(f'{r}/{x}')):
        p=os.path.join(r,d,sub) if sub else os.path.join(r,d)
        if os.path.isdir(p):
            for f in sorted(os.listdir(p)):
                if len(f)>2 and f.endswith('.c') and f not in seen: seen.add(f); print(os.path.join(p,f))
