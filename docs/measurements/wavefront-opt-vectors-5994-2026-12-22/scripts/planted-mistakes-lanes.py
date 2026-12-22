exec(open('/tmp/claude-0/s/624688678718/scratchpad/v/mut.py').read().split("def run(i):")[0].replace("only=sys.argv[1:]","only=[]"))
V='src/buster/compiler/c_wavefront_opt_b1_vec.c'
M=[('no groups',V,'(kinds[p - 1u] == WF_TOK_IDENT || kinds[p - 1u] == WF_TOK_RPAREN)','kinds[p - 1u] == WF_TOK_IDENT'),
('group: last name only',V,'for (uint32_t n = first; n < p && written; n += 1u)','for (uint32_t n = p - 1u; n < p && written; n += 1u)'),
('no generic before',V,'(kinds[before] == WF_TOK_LPAREN || kinds[before] == WF_TOK_KW_GENERIC)','kinds[before] == WF_TOK_LPAREN'),
('no parenthesis after',V,'while (after < count && kinds[after] == WF_TOK_RPAREN)','while (after < count && kinds[after] == WF_TOK_EOF)'),
('no prefix increment',V,'b == WF_TOK_INC || b == WF_TOK_DEC || a ==','a =='),
('no postfix decrement',V,'a == WF_TOK_INC || a == WF_TOK_DEC ||','a == WF_TOK_INC ||'),
('names dropped when full',V,'bool found = fc->vec_written_count > cap;','bool found = false;')]
def run(i):
    name,f,a,b=M[i]; d=f'{S}/m5/a{i}'; os.makedirs(d+'/tools',exist_ok=True)
    shutil.copytree(R+'/src',d+'/src',dirs_exist_ok=True); shutil.copytree(R+'/tools/wavefront',d+'/tools/wavefront',dirs_exist_ok=True)
    t=open(d+'/'+f).read()
    if t.count(a)!=1: return (name,'PATTERN %d'%t.count(a))
    open(d+'/'+f,'w').write(t.replace(a,b))
    r=sh(f'cd {d} && clang -O1 {Z} -w -fno-pie -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_opt_cc.c -o opt')
    if r.returncode: return (name,'BUILD '+r.stderr[:300])
    r=sh(f'cd {d} && ./opt -O2 --opt-strict -w -c {R}{T}opt_exec/vectors.c -o v.o')
    return (name,'vectors.c refused: '+r.stderr.strip()[-80:] if r.returncode else 'NOT CAUGHT')
with cf.ThreadPoolExecutor(2) as x:
    for n,r in x.map(run,range(len(M))): print(f'{n:28} {r}')
