import subprocess,time
B="/home/user/buster/build/buster-opt"
def t(src,*a):
    open("/dev/shm/q.c","w").write(src); best=9
    for _ in range(3):
        s=time.perf_counter(); r=subprocess.run([B,"--wf-opt","-O2","--opt-strict",*a,"-c","/dev/shm/q.c","-o","/dev/shm/q.o"],capture_output=True); best=min(best,time.perf_counter()-s)
    assert r.returncode==0,r.stderr[:300]
    return best*1e3
fn=lambda i:f"long f{i}(long a, long b) {{ long s = a * {i%97+2} + b; long i = 0; while (i < b) {{ if ((s & {i%7+1}) == 0) {{ s = s + i * {i%13+1}; }} else {{ s = s - (i >> 1); }} i = i + 1; }} return s; }}\n"
def forms(n):
    f="".join(map(fn,range(n)))
    return {
     "functions only": (f,),
     "declarations + one main with n calls": ("".join(f"long f{i}(long a, long b);\n" for i in range(n))+"int main(void) { long t = 0;\n"+"".join(f"t = t + f{i}(t & 15, {i%5});\n" for i in range(n))+"return (int)t; }\n",),
     "one main, n calls of one function": ("long g(long a, long b);\nint main(void) { long t = 0;\n"+"".join(f"t = t + g(t & 15, {i%5});\n" for i in range(n))+"return (int)t; }\n",),
     "functions + calls 50 a caller": (f+"".join(f"long c{k}(long t) {{\n"+"".join(f"t = t + f{i}(t & 15, {i%5});\n" for i in range(k*50,k*50+50))+"return t; }\n" for k in range(n//50)),),
     "functions + one main": (f+"int main(void) { long t = 0;\n"+"".join(f"t = t + f{i}(t & 15, {i%5});\n" for i in range(n))+"return (int)t; }\n",),
     "functions + one main, -fno-inline": (f+"int main(void) { long t = 0;\n"+"".join(f"t = t + f{i}(t & 15, {i%5});\n" for i in range(n))+"return (int)t; }\n","-fno-inline"),
     "one main, n additions, no call": ("long g;\nint main(void) { long t = g;\n"+"".join(f"t = t * {i%9+3} + {i%5};\n" for i in range(n))+"return (int)t; }\n",),
    }
N=(2000,4000,8000,16000); rows={}
for n in N:
    for k,a in forms(n).items(): rows.setdefault(k,[]).append(t(*a))
for k,v in rows.items(): print(f"{k:42}"+"".join(f"{x:9.1f}" for x in v)+f"   last doubling x{v[-1]/v[-2]:.2f}")
