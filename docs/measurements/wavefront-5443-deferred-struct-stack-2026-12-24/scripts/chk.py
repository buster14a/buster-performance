import sys,subprocess,glob,collections
from concurrent.futures import ThreadPoolExecutor as T
cc=sys.argv[1:]
fs=[f for f in sorted(glob.glob('*.c')) if f!='k2.c']
def r(f):
    try: p=subprocess.run(['bash','-c','ulimit -s 8192 -c 0;exec "$@"','x',*cc,'-c',f,'-o',f'/tmp/o{hash(tuple(cc))&0xffff}_{f}.o'],capture_output=True,timeout=60)
    except subprocess.TimeoutExpired: return f,'timeout',''
    return f,p.returncode,p.stderr.decode(errors='replace').strip()[-60:]
with T(2) as t: R=list(t.map(r,fs))
print(cc[0].split('/')[-1],len(fs),collections.Counter(x[1] for x in R))
print(' too deep:',[x[0] for x in R if 'need each other' in x[2]])
print(' crashes:',[(x[0],x[1]) for x in R if x[1] not in (0,1)][:12])
