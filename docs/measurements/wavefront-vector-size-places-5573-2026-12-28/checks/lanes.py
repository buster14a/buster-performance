import subprocess,os,concurrent.futures as cf,collections
S=os.path.dirname(os.path.abspath(__file__)); W=S+'/lanes'; os.makedirs(W,exist_ok=True)
E={'bad_f':'v * 0.1','bad_i':'n + 5000000000','bad_var':'v * d','bad_sum':'v + (d + 1.0)','bad_deep':'v * (v + 0.1)','bad_left':'(0.25 * v - 0.3) * 2.0','ok_f':'v * 2.0','ok_i':'n + 5L','ok_deep':'(0.5 * v + 1.0) * (v - 0.25)','ok_inf':'v * __builtin_inf()'}
P={'stmt':'({e});','init':'__typeof__({e}) x = {e}; use(&x);','assign':'v = (F)({e});','ret_arg':'take((F)({e}));','index':'g[(int)({e})[0]] = 1;','cond':'if (({e})[0]) {{ g[1] = 2; }}','while':'while (({e})[1]) {{ break; }}','for_head':'for (F q = (F)({e}); g[0]; g[0] = 0) {{ use(&q); }}','for_cond':'for (; ({e})[0]; ) {{ break; }}','for_step':'for (int i = 0; i < 1; i += 1, ({e})) {{ }}','switch':'switch ((int)({e})[0]) {{ case 1: break; }}','tern':'v = g[0] ? (F)({e}) : v;','comma':'(g[0], ({e}));','stmtexpr':'v = ({{ F k = v; (F)({e}); }});','stmtexpr_decl':'v = ({{ float w = 1; __typeof__({e}) z = {e}; (void)w; (F)z; }});','call_mid':'take2(1, (F)({e}), 2);','literal':'use(&(F){{ ({e})[0] }});','and':'if (g[0] && ({e})[0]) {{ }}','not':'g[0] = !({e})[0];','cast':'(void)({e});','array':'F a[2] = {{ (F)({e}), v }}; use(a);','member':'struct {{ F m; }} s = {{ (F)({e}) }}; use(&s.m);','ret':'return (int)({e})[0];','do':'do {{ }} while (({e})[0] == 12345.0f);','compound':'v += (F)({e});','sizeof':'g[0] = sizeof({e});','nested':'take((F)(v + (F)({e})));','lt':'g[0] = ({e})[0] < 1;'}
C={'c_mul':'v *= 0.1;','c_ok':'v *= 0.5;','c_add_i':'n += 5000000000;','c_var':'v -= d;','c_for':'for (int i = 0; i < 1; i += 1, v *= 0.1) { }','c_if':'if ((v *= 0.1)[0]) { }'}
rows=[(p,e,P[p].format(e=E[e])) for p in P for e in E]+[('compound',c,C[c]) for c in C]
def one(i):
    p,e,s=rows[i]; n=f'{W}/{i}'
    open(n+'.c','w').write(f'typedef float F __attribute__((vector_size(16))); typedef int N __attribute__((vector_size(16))); void use(void*); void take(F); void take2(int, F, int); extern int g[8]; int f(F v, N n, double d) {{ {s} return 0; }}\n')
    r=[]
    for c in (['clang','-w'],[S+'/dev0/buster-cc'],[S+'/dev0/buster-opt','--wf-opt','-O2']):
        q=subprocess.run(c+['-c',n+'.c','-o',n+'.o'],capture_output=True,text=True); r.append((q.returncode,q.stderr.strip()[-110:]))
    return r
with cf.ThreadPoolExecutor(5) as ex: res=list(ex.map(one,range(len(rows))))
c=collections.Counter()
for r,x in zip(rows,res):
    a=[q[0]!=0 for q in x]; c[a[0]==a[1]==a[2],a[0]]+=1
    if not(a[0]==a[1]==a[2]): print(r[:2],'clang',a[0],'cc',a[1],'opt',a[2],'|',r[2][:70],'|',x[1][1][-90:] if a[1] else '')
print(len(rows),dict(c))
