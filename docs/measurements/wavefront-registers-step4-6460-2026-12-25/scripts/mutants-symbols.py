# mutsym.py: faults in how the module's symbols grow, against wf_gates --fixture tables and opt_exec/symbols.c
import subprocess,os,shutil
S='/tmp/claude-0/s/038137940478/scratchpad/step4/'; T='/home/user/buster-6460'
IR='src/buster/compiler/c_wavefront_opt_ir.c'; CG='src/buster/compiler/c_wavefront_opt_codegen.c'; B1='src/buster/compiler/c_wavefront_opt_b1_common.c'
M=[('control',None,None,None),
('a table that grows loses what it had',IR,'        memcpy(room, table, (size_t)used * size);\n','        (void)used;\n'),
('a table that grows loses its last element',IR,'        memcpy(room, table, (size_t)used * size);\n','        memcpy(room, table, (size_t)(used - 1u) * size);\n'),
('the places are not cleared behind the old ones',CG,'        memset(homes + before, 0, (size_t)(cg->home_cap - before) * sizeof(WfOptHome));\n','        memset(homes + before, 0xFF, (size_t)(cg->home_cap - before) * sizeof(WfOptHome));\n'),
('the places are lost when they grow',CG,'        memcpy(homes, cg->homes, (size_t)before * sizeof(WfOptHome));\n','        memset(homes, 0, (size_t)before * sizeof(WfOptHome));\n'),
('the places do not grow',CG,'    if (BUSTER_UNLIKELY(cg->home_cap < cg->mod.sym_cap) && !wf_opt_codegen_grow_homes_cold(cg))\n','    if (BUSTER_UNLIKELY(cg->home_cap < cg->mod.sym_cap) && cg->home_cap == 0u && !wf_opt_codegen_grow_homes_cold(cg))\n'),
('the symbols do not grow',IR,'    if (BUSTER_UNLIKELY(mod->sym_count >= mod->sym_cap))\n','    if (BUSTER_UNLIKELY(mod->sym_count >= mod->sym_cap && mod->sym_cap == 0u))\n'),
]
for k,(n,f,a,b) in enumerate(M):
    D='/dev/shm/ms'; shutil.rmtree(D,ignore_errors=True); os.makedirs(D+'/build')
    subprocess.run('cd %s && git ls-files -z build.sh src tools cmake | xargs -0 cp --parents -t %s'%(T,D),shell=True)
    if f:
        s=open(D+'/'+f).read(); assert s.count(a)==1,(n,s.count(a)); open(D+'/'+f,'w').write(s.replace(a,b))
    r=subprocess.run(['nice','-n','10','bash',S+'build-loose.sh',D,D+'/build/opt'],capture_output=True,text=True)
    if not os.path.exists(D+'/build/opt'): print(n,'NOT BUILT',(r.stdout+r.stderr)[:300]); continue
    q=subprocess.run([D+'/build/opt','-O2','-w','--opt-strict','-c',T+'/tests/wavefront/opt_exec/symbols.c','-o','/dev/shm/sy/m.o'],capture_output=True); q=subprocess.run('clang -no-pie /dev/shm/sy/m.o -o /dev/shm/sy/m && /dev/shm/sy/m | cmp - /dev/shm/sy/s2.txt',shell=True,capture_output=True) if q.returncode==0 else q; print('   symbols.c:','right' if q.returncode==0 else 'wrong',flush=True)
    g=subprocess.run([T+'/build/wf_gates','--fixture','tables',S+'cc-k0',subprocess.run(['which','clang'],capture_output=True,text=True).stdout.strip(),D+'/build/opt'],capture_output=True,text=True,cwd=T)
    L=[l for l in (g.stdout+g.stderr).split('\n') if 'FAIL' in l or 'prints something' in l]; new=[l for l in L if 'string' in l]
    print('%-52s %s'%(n,'not caught' if g.returncode==0 else 'CAUGHT, %d lines, of strings %d: %s'%(len(L),len(new),(new or L or ['?'])[0][:110])),flush=True)
