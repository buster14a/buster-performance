exec(open('/tmp/claude-0/s/624688678718/scratchpad/v/mut.py').read().split("def run(i):")[0].replace("only=sys.argv[1:]","only=[]"))
M=[('parameters at 16',E,'p->end = ((p->end - 16 + align - 1) & -align) + 16;','p->end = ((p->end - 16 + (align > 16 ? 16 : align) - 1) & -(align > 16 ? 16 : align)) + 16;'),
('stack not aligned',E,'    if (e->arg_align > 16u)\n','    if (e->arg_align > 64u)\n'),
('variable argument at 16',E,'wf_ke_ri(e, WF_MOP2_ADD_RI, 8u, at, align - 1);\n        wf_ke_ri(e, WF_MOP2_AND_RI, 8u, at, -align);','wf_ke_ri(e, WF_MOP2_ADD_RI, 8u, at, 15);\n        wf_ke_ri(e, WF_MOP2_AND_RI, 8u, at, -16);'),
('arguments at 16',A,'const int32_t align = ty == WF_IR_TY_I128 ? 16 : (int32_t)wf_ir_abi_align(cls);\n            stk','const int32_t align = ty == WF_IR_TY_I128 || wf_ir_abi_align(cls) > 16u ? 16 : (int32_t)wf_ir_abi_align(cls);\n            stk'),
('the argument\'s own type',K,'passed_ty = wf_ty_is_vector(fc->eng, pty) ? pty : passed_ty;','')]
def run(i):
    name,f,a,b=M[i]; d=f'{S}/m4/a{i}'; shutil.rmtree(d,ignore_errors=True); os.makedirs(d+'/tools')
    shutil.copytree(R+'/src',d+'/src'); shutil.copytree(R+'/tools/wavefront',d+'/tools/wavefront')
    t=open(d+'/'+f).read()
    if t.count(a)!=1: return (name,'PATTERN %d'%t.count(a))
    open(d+'/'+f,'w').write(t.replace(a,b))
    r=sh(f'cd {d} && clang -O1 {Z} -w -fno-pie -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_opt_cc.c -o opt')
    if r.returncode: return (name,'BUILD '+r.stderr[:300])
    X=f'{R}{T}opt_exec'; by=[]
    for v in ('','--opt-verify'):
        r=sh(f'cd {d} && clang -c {X}/abi_main.c -o m.o && clang -w -DSIDE=a -DOTHER=b -c {X}/abi.c -o ca.o && clang -w -DSIDE=b -DOTHER=a -c {X}/abi.c -o cb.o && ./opt -O2 --opt-strict {v} -w -DSIDE=a -DOTHER=b -c {X}/abi.c -o oa.o && ./opt -O2 --opt-strict {v} -w -DSIDE=b -DOTHER=a -c {X}/abi.c -o ob.o')
        if r.returncode: by.append('checker' if v else 'REFUSED'); continue
        for p in ('oa.o ob.o','oa.o cb.o','ca.o ob.o'):
            if v: break
            r=sh(f'cd {d} && clang {p} m.o -o x && ./x',30)
            if r.returncode: by.append('abi '+p.replace('.o',''))
    return (name,', '.join(by) or 'NOT CAUGHT')
with cf.ThreadPoolExecutor(4) as x:
    for n,r in x.map(run,range(len(M))): print(f'{n:28} {r}')
