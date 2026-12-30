#!/usr/bin/env python3
# mkcen.py TREE OUTDIR: a buster-opt of TREE that says with CEN=1 which functions -O0 reads a second time, and why; built at -O1
import sys,re,os,shutil,subprocess
S="/tmp/claude-0/s/848741719886/scratchpad"
tree,out=sys.argv[1:3]; d='/dev/shm/cen-'+os.path.basename(out); shutil.rmtree(d,ignore_errors=True); shutil.copytree(tree+'/src',d+'/src')
O=d+'/src/buster/compiler/opt/'
for f in ('b1_sink.c','b1_vec.c'):
    L=open(O+f).read().split('\n')
    for i,l in enumerate(L):
        m=re.match(r'^(\s*)fc->unread = (?:fc->unread \|\| (.*)|(true));',l)
        if m: L[i]='%s{ if (%s) { fc->unread = true; if (cen_on()) fprintf(stderr, "CENSUS unread %s:%d\\n"); } }'%(m[1],m[2] or 'true',f,i+1)
    open(O+f,'w').write('\n'.join(L))
s=open(O+'b1.c').read(); a='#include'; i=s.rindex('\n',0,s.index('typedef struct Wf')); s=s[:i]+'\nstatic int cen_on(void) { return 1; }\n'+s[i:]; open(O+'b1.c','w').write(s)
s=open(O+'codegen.c').read()
m=re.search(r'\n(\s*)if \(BUSTER_UNLIKELY\(!eng->failed && \(!built \|\| mc->last_unread\)\)\)\n\s*\{\n',s); assert m
s=s[:m.start()]+'\n'+m[1]+'if (cen_on()) fprintf(stderr, "CENSUS fn tokens=%u\\n", fn->tok_count);'+s[m.start():m.end()]+m[1]+'    if (cen_on()) fprintf(stderr, "CENSUS check %.*s built=%d unread=%d tokens=%u\\n", (int)eng->ident_str_len[fn->name_id], (const char*)wf_ident_ptr(eng, fn->name_id), built, mc->last_unread, fn->tok_count);\n'+s[m.end():]
open(O+'codegen.c','w').write(s)
sh='''cd %s; mapfile -d '' -t z < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags); cd %s; mkdir -p %s
clang "${z[@]}" -O1 -w -fno-strict-aliasing -fsigned-char -ffp-contract=off -fno-pie -Isrc src/buster/app/opt.c -o %s/buster-opt -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start'''%(tree,d,out,out)
print(subprocess.run(['bash','-c',sh],capture_output=True,text=True).stderr[:1500])
