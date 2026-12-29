import subprocess,sys
def syms(f):
    d={}
    for l in subprocess.run(['nm','-S','-n','--defined-only',f],capture_output=True,text=True).stdout.split('\n'):
        p=l.split()
        if len(p)==4 and p[2] in 'tT': d.setdefault(p[3],(int(p[0],16),int(p[1],16)))
    return d
b,h=syms(sys.argv[1]),syms(sys.argv[2]); last=None
print('text shift by address of the first build:')
for a,n in sorted((v[0],n) for n,v in b.items()):
    if n in h and h[n][0]-a!=last: last=h[n][0]-a; print('  %#x %-40s %d'%(a,n,last))
