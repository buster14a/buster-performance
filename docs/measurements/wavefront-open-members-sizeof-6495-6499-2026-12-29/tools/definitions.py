import subprocess,sys,collections
S='/tmp/claude-0/s/459211951832/scratchpad'
C={}
T={'tag':('struct N { int a; }','struct N','struct N v; v.a = 1; return v.a'),
   'enum':('enum N { EA, EB }','enum N','return EB'),
   'enumc':('enum { EA, EB }','int','return EB'),
   'union':('union N { int a; char b; }','union N','union N v; v.b = 1; return v.b'),
   'arr':('struct N { int a; } [2]','struct N[2]','struct N v; v.a = 1; return v.a'),
   'ptr':('struct N { int a; } *','struct N*','struct N v; v.a = 1; return v.a'),
   'nested':('char[sizeof(struct N { int a; })]','char[4]','struct N v; v.a = 1; return v.a')}
W={'value':'int x = {b};','plus':'int x = y + {b};','minus':'int x = {b} - y;','call':'int x = g({b});','arg2':'int x = h(y, {b} + y);','assign':'int x; x = {b};','assignp':'int x; *(&x) = y ? {b} : 3;','andand':'int x = y && {b};','cmp':'int x = {b} == y;','long':'long x = {b};','dbl':'double x = {b};','cast':'char x = (char){b};','neg':'int x = -{b};','not':'int x = !{b};','cond':'int x = 1 ? 2 : {b};','condv':'int x = y ? 2 : {b};','comma':'int x = (y, {b});','stat':'static int x = {b};','stmt':'{b}; int x = 0;','arr':'int q[1 + {b}]; int x = (int)sizeof q;','init':'int q[2] = { y, {b} }; int x = q[1];','idx':'int x = p[{b}];','sizeof':'int x = (int)sizeof({b});','sizeof1':'int x = (int)sizeof(1 + {b});','typeof':'__typeof__({b}) x = 0;','generic':'int x = _Generic({b}, int: 1, default: 2);','genarm':'int x = _Generic(1, int: {b}, default: 2);','genarm2':'int x = _Generic(1, long: {b}, default: 2);','innersz':'int x = (int)sizeof(1 + sizeof({b}));','chooser':'int x = __builtin_choose_expr({b}, 1, 2);','const':'int x = __builtin_constant_p({b});','auto':'__auto_type x = {b};','dead':'int x = 0 ? {b} : 2;','ptrd':'int x = *(p + {b});','bits':'struct Z { int z : 1 + {b}; }; int x = 0;'}
for k,(d,u,use) in T.items():
    for order,args in (('a',f'{d}, int'),('b',f'int, {d}'),('twice',f'{d}, {u}'),('rev',f'{u}, {d}'),('dup',f'{d}, {d}')):
        b=f'__builtin_types_compatible_p({args})'
        for w,e in W.items(): C[f'{k}_{order}_{w}']=f'int y; int* p; int g(int); int h(int, int);\nint f(void) {{ {e.replace("{b}",b)} {use} + (int)x; }}'
D=sys.argv[1:]
cnt=collections.Counter(); ex={}
for n,s in C.items():
    open('df.c','w').write(s+'\n')
    ref=subprocess.run(['clang','-std=gnu17','-w','-fsyntax-only','df.c'],capture_output=True,text=True)
    row=[]
    for d in D:
        a=subprocess.run([S+'/'+d+'/buster-cc','-w','-c','df.c','-o','/dev/null'],capture_output=True,text=True); b=subprocess.run([S+'/'+d+'/buster-opt','-O2','-w','-c','df.c','-o','/dev/null'],capture_output=True,text=True)
        row.append(('.' if a.returncode==ref.returncode else 'X')+('.' if b.returncode==ref.returncode else 'X')); m=a.stderr or b.stderr
    if any('X' in r for r in row): k=(n.split('_')[2],ref.returncode,*row); cnt[k]+=1; ex.setdefault(k,(n,m.strip()[-80:]))
print(len(C),D)
for k,v in sorted(cnt.items()): print(v,k,ex[k])
