import sys
# split.py DUMP PREFIX: one file per DUMP section, PREFIX-N.dump (N from 1), and a summary line per section
src,pre=sys.argv[1:3]; n=0; out=None
for ln in open(src):
    if ln.startswith('DUMP'):
        n+=1; out and out.close(); out=open(f'{pre}-{n}.dump','w'); print(n, ln.strip())
    out.write(ln)
out and out.close()
