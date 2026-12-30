# join6997.py: resolves the conflicts of O1 with #6997 in the tree at argv[1], whose files have diff3 markers
import sys,re
R=sys.argv[1]+'/'
def blocks(f):
    s=open(R+f).read(); out=[];pos=0
    for m in re.finditer(r'<<<<<<< [^\n]*\n(.*?)\|\|\|\|\|\|\| [^\n]*\n(.*?)=======\n(.*?)>>>>>>> [^\n]*\n',s,re.S): out.append((m.start(),m.end(),m[1],m[2],m[3]))
    return s,out
def res(f,fs):
    s,b=blocks(f); assert len(b)==len(fs),(f,len(b)); 
    for (a,e,o,_,t),g in reversed(list(zip(b,fs))): s=s[:a]+g(o,t)+s[e:]
    open(R+f,'w').write(s)
ours=lambda o,t:o
C='src/buster/compiler/'
res(C+'lower.c',[ours])
res(C+'lower_walk_expr.c',[lambda o,t:t.replace('coty','ccode')])
sh='(32u - BUSTER_WF_MEMB_L1_SHIFT)'
def cache(o,t): assert o.count(sh)==1; return o.replace(sh,'eng->member_l1_shift')
def plain(o,t): return ''.join(l for l in t.splitlines(True) if 'opt_sig' not in l)
res(C+'opt/b1.c',[ours,cache,plain,ours])
res(C+'opt/b1_sink.c',[plain,lambda o,t:o.replace('plain_words != NULL','plain != 0u'),ours])
res(C+'opt/state.h',[ours])
res(C+'opt/capture.c',[ours]*5)
res('src/tests/compiler/opt/opt.c',[ours])
def cnt(o,t):
    a,b=[int(re.search(r', (\d+)u',x)[1]) for x in (o,t)]; return re.sub(r', \d+u',', %du'%(a+b-39),o,count=1)
res('src/tests/compiler/gates_opt.c',[cnt])
# What the merge can't see: the optimizer uses the phrase readers since O1, and #6997 gave them definitions and structures.
f=C+'lower_decl_phrase.c'; s=open(R+f).read()
def rep(a,b,n=1):
    global s
    assert s.count(a)==n,(s.count(a),a[:90]); s=s.replace(a,b)
s=s.replace('wf_fs_keeps_inline','wf_fs_takes_bodies')
rep("// Whether an inline function's body is kept back here. The optimizer stores it with the others, which the general reading does.\n","// Whether a function's body is queued or kept back here. The optimizer stores all of them, which the general reading does.\n")
rep("            if (((around ^ f->around) & f->around_mask) == 0u && f->use == WF_PHRASE_FUNCTION && inlines == 0u &&\n","            if (((around ^ f->around) & f->around_mask) == 0u && f->use == WF_PHRASE_FUNCTION && inlines == 0u && wf_fs_takes_bodies(eng) &&\n")
rep("                eng->structs[sid].lazy_flags |= BUSTER_WF_STRUCT_LAZY;\n            }\n            if (is_typedef)\n","                eng->structs[sid].lazy_flags |= BUSTER_WF_STRUCT_LAZY;\n#if BUSTER_WF_OPT\n                wf_opt_struct_completes(eng, sid, tag);\n#endif\n            }\n            if (is_typedef)\n")
open(R+f,'w').write(s)
