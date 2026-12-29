import os,sys,subprocess,random,statistics as st,ctypes,struct,fcntl,time
W=os.path.dirname(os.path.abspath(__file__)); N=int(sys.argv[1]); bins=sys.argv[2:]; random.seed(int(time.time()))
rd=lambda p:[x for x in open(p,'rb').read().split(b'\0') if x]
for c in ('musl1336','lua33','ctest220'):
    a=rd(f'{W}/args/{c}.flags')+rd(f'{W}/args/{c}.units'); d=f'/dev/shm/w4961ctx.{c}'; os.makedirs(d,exist_ok=True)
    v={b:[] for b in bins}
    for b in bins: subprocess.run([f'{W}/bin/{b}'.encode()]+a,cwd=d)
    for i in range(N):
        o=bins[:]; random.shuffle(o)
        for b in o:
            r=subprocess.run([b'perf',b'stat',b'-x,',b'-e',b'cycles:u,cycles:k,instructions:u,branch-misses:u',b'taskset',b'-c',b'3',f'{W}/bin/{b}'.encode()]+a,cwd=d,capture_output=True)
            x=[float(l.split(',')[0]) for l in r.stderr.decode().splitlines() if ',' in l]
            assert r.returncode==0,r.stderr[-300:]
            v[b].append((x[0]+x[1],x[0],x[1],x[2],x[3]))
    m0=[st.median(q[i] for q in v[bins[0]]) for i in range(5)]
    for b in bins:
        m=[st.median(q[i] for q in v[b]) for i in range(5)]
        print(f'{c:9} {b:6} cycles {m[0]/1e6:8.2f}M {100*m[0]/m0[0]-100:+6.2f}%  user {m[1]/1e6:7.2f}M {100*m[1]/m0[1]-100:+6.2f}%  kernel {m[2]/1e6:6.2f}M  instr {m[3]/1e6:7.2f}M {100*m[3]/m0[3]-100:+6.2f}%  bmiss {m[4]/1e3:.0f}k',flush=True)
    subprocess.run(['rm','-rf',d])
