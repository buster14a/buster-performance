import itertools,subprocess,sys
D=sys.argv[1]
init=['int i = 0','int i = 7, j = 3','int i','long i = a','char i = 1','i = 0','','int i = a + 1','int i = -1','register int i = 0','static int i = 3','C int i = 2','__attribute__((unused)) int i = 5','int i = 0, *q = &i','unsigned char i = 300','float i = 0','struct { int x; } i2 = { 3 }','int v[2] = { 1, 2 }','a++','(void)a','const int i = 4']
cond=['','i < 9','0','1','a > 3','i','a && i < 3','({ int t = a; t < 5; })']
step=['','i++','i += 2','a--','i = i + a, a -= 1','({ g++; })']
body=['g += a;','{ if (a == 2) continue; if (a > 7) break; g += a; a++; }',';','{ C int w = 1; if (a == 3) continue; if (a > 9) break; g += w; a += 2; }','if (a) break; else g++;','for (int k = 0; k < 2; k++) { if (k) continue; g += k; if (a) break; }','switch (a) { case 1: break; default: g += 2; }','while (a < 4) { a++; if (a == 3) break; }','{ return 5; }']
hd='extern int g; void done(int *); extern int i;\n#define C __attribute__((cleanup(done)))\n'
A=[];B=[];n=0
for x,c,s,b in itertools.product(init,cond,step,body):
    if n%3==0 or 'C int' in x+b:
        t='for (%s; %s; %s) %s'%(x,c,s,b); f='int f%d(int a) { %%s%s return a; }\n'%(n,t.replace('%','%%')); A.append(f%'struct S { int z; }; '); B.append(f%'')
    n+=1
print(len(A),'functions'); bad=0; tot=0; ref=0
def comp(L,name):
    open(name+'.c','w').write(hd+''.join(L)); q=subprocess.run([D+'/buster-cc','-w','-c',name+'.c','-o',name+'.o'],capture_output=True,text=True)
    if q.returncode: return None,q.stderr
    subprocess.run(['objcopy','-O','binary','--only-section=.text',name+'.o',name+'.bin']); r=subprocess.run(['objdump','-r','-j','.text',name+'.o'],capture_output=True,text=True).stdout.split('\n')[3:]
    return open(name+'.bin','rb').read(),r
i=0
while i<len(A):
    k=60; a=comp(A[i:i+k],'a'); b=comp(B[i:i+k],'b')
    if a[0] is None or b[0] is None:
        for j in range(i,min(i+k,len(A))):
            x=comp([A[j]],'a'); y=comp([B[j]],'b')
            if (x[0] is None)!=(y[0] is None) or x!=y and x[0] is not None: bad+=1; print('differ',A[j][:200],x[1][:80] if x[0] is None else '') if bad<4 else 0
            ref+=x[0] is None; tot+=1
    else:
        tot+=min(k,len(A)-i)
        if a!=b: bad+=1; print('differ in',i)
    i+=k
print(tot,'pairs, refused alike',ref,', bad',bad)
