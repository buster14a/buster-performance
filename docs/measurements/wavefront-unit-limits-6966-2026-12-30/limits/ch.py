import subprocess as sp,sys,random
D=sys.argv[1]; R=random.Random(int(sys.argv[2])); w='/tmp/lm/ch/'+sys.argv[2]
S='struct S{struct S*n;int v;struct S*a[1];struct{struct S*m;int q;}d;volatile int w;};\n'
bad=0;tot=0
for t in range(int(sys.argv[3])):
    fs=[];exp=[]
    for k in range(6):
        pre=R.choice([0,0,R.randint(1,60),R.randint(1200,2900)]); n=R.choice([R.randint(1,70),R.randint(200,420),R.randint(3000,9000),12000])
        links=[R.choice(['->n','->n','->n','->n','->d.m','->a[0]']) if R.random()<.5 else '->n' for _ in range(n)]
        c='s'+''.join(links); form=R.choice(['v','v','as','cond','inc','addr','two','q'])
        p=''.join(f's->v*{i%7+1}+' for i in range(pre)); val=sum((i%7+1)*3 for i in range(pre))
        e,x={'v':(c+'->v',3),'as':(f'({c}->q2)',None),'cond':(f'({c}?{c}->v:9)',3),'inc':(f'({c}->w++,{c}->w)',None),'addr':(f'(&*{c}==s)',1),'two':(f'{c}->v*{c}->d.q',15),'q':(f'{c}->d.q',5)}[form]
        if x is None: e,x=c+'->v',3
        fs.append(f'int f{k}(struct S*s){{int r={p}{e};return r;}}'); exp.append(val+x)
    src=S+'\n'.join(fs)+'\nint printf(const char*,...);int main(void){struct S s={0};s.n=&s;s.v=3;s.a[0]=&s;s.d.m=&s;s.d.q=5;'+''.join(f'printf("%d ",f{k}(&s));' for k in range(6))+'return 0;}\n'
    open(w+'.c','w').write(src); want=' '.join(map(str,exp))
    for d in([D+'/buster-cc'],[D+'/buster-opt','-O2'],[D+'/buster-opt','-O0']):
        tot+=1; r=sp.run(d+['-w','-c',w+'.c','-o',w+'.o'],capture_output=True,text=True)
        if r.returncode: print('REF',r.returncode,d[0][-10:],r.stderr[:90]); bad+=1; continue
        sp.run(['clang',w+'.o','-o',w],capture_output=True); o=sp.run([w],capture_output=True,text=True).stdout.strip()
        if o!=want: bad+=1; print('BAD',d,o,'|',want)
print('done',tot,'bad',bad)
