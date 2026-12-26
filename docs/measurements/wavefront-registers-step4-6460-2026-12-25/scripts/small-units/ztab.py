import sys
R=[]
for l in open(sys.argv[1],errors='replace'):
    p=l.split()
    if len(p)==5 and p[2] in '012': R.append((int(p[4]),int(p[3]),int(p[2]),p[0],int(p[1])))
R.sort(reverse=True); print('all: %.0f KiB in %d calls'%(sum(r[0] for r in R)/1024,sum(r[1] for r in R)))
for b,c,k,f,l in R[:int(sys.argv[2])]: print('%8.0f KiB %6d calls %8.0f B each  %s %s:%d'%(b/1024,c,b/c,('memset','zalloc','b2zalloc')[k],f,l))
