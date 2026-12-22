# mutt.py: the current tree with one planted fault each in the phrase reader, built and run with --test.
import subprocess,shutil,os,sys
from concurrent.futures import ThreadPoolExecutor
S='/tmp/claude-0/s/544133633855/scratchpad'; R='/home/user/buster'; F='src/buster/compiler/c_wavefront_decl_phrase.c'
M={'volatile typedef accepted':[(' && storage == 0u && !f.is_volatile)',' && storage == 0u)')],
'own const lost':[('(own != 0u ? BUSTER_WF_TYEX_TOP_CONST : 0u)','0u')],
'pointee const lost':[('(target != 0u ? BUSTER_WF_TYEX_PTR_CONST : 0u)','0u')],
'type binding ignored':[('f->kinds != key || f->first_bind != first_bind ||','f->kinds != key ||'),('_mm_crc32_u64(first_bind, key)','_mm_crc32_u64(first_bind != 0u ? 1u : 0u, key)')],
'my bug: always_inline with a visibility':[('(effect & WF_AMEMO_INLINE) != 0u;','effect == WF_AMEMO_INLINE;')],
'my bug: a list behind the name':[('kinds[name] == WF_TOK_IDENT ? datas[name] : 0u','datas[name]')],
'visibility lost':[('f->ex | (vis & f->vis_mask)','f->ex')],
'array size lost':[('n > 0 ? wf_array_dim(eng, n) : 0u','0u')],
'one inline body too few':[('eng->inl_def_count += 1u;',';')],
'(void) keeps parameters':[('e->kept[1] = special ? UINT16_MAX : 0u;','e->kept[1] = UINT16_MAX;')]}
if len(sys.argv)>1: M={k:v for k,v in M.items() if any(a in k for a in sys.argv[1:])}
def one(x):
    n,(name,reps)=x; d='%s/mutt%d'%(S,n); os.makedirs(d,exist_ok=True)
    for t in 'src','tools': shutil.copytree(R+'/'+t,d+'/'+t,dirs_exist_ok=True)
    s=open(d+'/'+F).read()
    for a,b in reps:
        if s.count(a)!=1: return '%-42s %d matches of %s'%(name,s.count(a),a[:50])
        s=s.replace(a,b)
    open(d+'/'+F,'w').write(s)
    c=subprocess.run('clang -O1 -march=znver4 -mno-sse4a -fno-strict-aliasing -Wno-initializer-overrides -Isrc -fno-pie -no-pie tools/wavefront/wf_driver.c -o drv -lm',shell=True,cwd=d,capture_output=True,text=True)
    if c.returncode: return name+' BUILD '+c.stderr[-300:]
    os.makedirs(d+'/run',exist_ok=True); r=subprocess.run(['timeout','60','../drv','--test'],cwd=d+'/run',capture_output=True,text=True)
    l=[x for x in r.stderr.split('\n') if 'FAIL' in x]; return '%-42s exit %d  %s'%(name,r.returncode,l[0][6:190] if l else '-')
with ThreadPoolExecutor(3) as p:
    for r in p.map(one,enumerate(M.items())): print(r)
