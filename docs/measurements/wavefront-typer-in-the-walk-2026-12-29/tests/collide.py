# collide.py DRIVERDIR...: nested operands whose questions share a slot of a small cache: siblings beside the nested one, and levels a fixed number of tokens apart
import subprocess,sys,time
S='/tmp/claude-0/s/848741719886/scratchpad/'
def pad(k): return ' + '.join(['0']*k)          # 2k-1 tokens
F={
 'extent, padded':lambda x,k:'(int)sizeof(char[(int)(1.5 * 2) + (%s ? 3 : 2) + %s])'%(x,pad(k)),
 'extent, siblings before':lambda x,k:'(int)sizeof(char[(int)(1.5 * 2) + %s + (%s ? 3 : 2)])'%(' + '.join(['(int)sizeof(char[2])']*k),x),
 'extent, siblings behind':lambda x,k:'(int)sizeof(char[(int)(1.5 * 2) + (%s ? 3 : 2) + %s])'%(x,' + '.join(['(int)sizeof(char[2])']*k)),
 'extent, nested siblings':lambda x,k:'(int)sizeof(char[(int)(1.5 * 2) + %s + (%s ? 3 : 2)])'%(' + '.join(['(int)sizeof(char[sizeof(char[2])])']*k),x),
 'constexpr, siblings':lambda x,k:'(sizeof(int) == sizeof(*(8 ? ((void*)((long)(%s + %s) * 0l)) : (int*)8)))'%(' + '.join(['(int)sizeof(char[2])']*k),x),
 'typeof, siblings':lambda x,k:'(__typeof__(%s + %s))1'%(' + '.join(['(int)sizeof(char[2])']*k),x),
}
DEPTH=int(sys.argv[2]) if len(sys.argv)>2 and sys.argv[2].isdigit() else 18
for name,f in F.items():
    for d in [a for a in sys.argv[1:] if not a.isdigit()]:
        worst=[]
        for k in range(1,41) if 'padded' in name else (1,3,5,8,13,16,17,21,22,23,32,64,70):
            x='3'
            for _ in range(DEPTH): x=f(x,k)
            open('/dev/shm/co.c','w').write('int s = %s;\n'%x)
            t=time.time()
            try: r=subprocess.run([S+d,'-w','-c','/dev/shm/co.c','-o','/dev/shm/co.o'],capture_output=True,text=True,timeout=1.5); w=time.time()-t; bad=r.returncode
            except subprocess.TimeoutExpired: w=9.0; bad=0
            worst.append((w,k,bad))
        worst.sort(reverse=True); print('%-26s %-14s'%(name,d),' '.join('%d: %s%s'%(k,'>1.5s' if w==9.0 else '%.0fms'%(w*1e3),' rc%d'%b if b else '') for w,k,b in worst[:5]))
