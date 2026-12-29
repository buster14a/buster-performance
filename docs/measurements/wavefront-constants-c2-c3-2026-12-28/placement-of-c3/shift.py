import subprocess,sys,collections
def nm(f):
    return {x[3]:(int(x[0],16),int(x[1],16)) for x in (l.split() for l in subprocess.run(['nm','-S','--defined-only',f],capture_output=True,text=True).stdout.split('\n')) if len(x)==4 and x[2] in 'tT'}
b,h=nm(sys.argv[1]),nm(sys.argv[2]); c=collections.Counter()
for k in b:
    if k in h and not k.endswith('_cold') and k.startswith('wf_'): c[h[k][0]-b[k][0]]+=b[k][1]
print(sys.argv[2][-40:],c.most_common(9))
