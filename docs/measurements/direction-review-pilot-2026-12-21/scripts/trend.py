import os,time,statistics,sys
D=["-c","-DSQLITE_THREADSAFE=0","-DSQLITE_OMIT_LOAD_EXTENSION","sqlite3.c","-o"]
bins=["c4a534a18","d5a07e542","main"]
def one(b):
    argv=[os.path.abspath(f"../bin/wf-cc-{b}")]+D+[f"/dev/shm/t_{b}.o"]
    t=time.perf_counter(); pid=os.posix_spawn(argv[0],argv,os.environ); _,st,ru=os.wait4(pid,0); dt=time.perf_counter()-t
    assert st==0; return dt*1e3, (ru.ru_utime)*1e3
for b in bins: one(b); one(b)
w={b:[] for b in bins}; u={b:[] for b in bins}
R=60
for r in range(R):
    order=bins[r%3:]+bins[:r%3]
    for b in order:
        a,c=one(b); w[b].append(a); u[b].append(c)
for b in bins:
    ws=sorted(w[b]); us=sorted(u[b])
    print(b, "wall min %.2f p25 %.2f med %.2f | user min %.2f med %.2f"%(ws[0],ws[R//4],statistics.median(ws),us[0],statistics.median(us)))
base=statistics.median(w["c4a534a18"]); 
for b in bins: print(b,"median ratio vs c4a534a18 %.3f, min ratio %.3f"%(statistics.median(w[b])/base, min(w[b])/min(w["c4a534a18"])))
