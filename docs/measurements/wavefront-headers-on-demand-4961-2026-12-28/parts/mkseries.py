# mkseries.py REPO OUT: the trees of the clean series as directories OUT/NN-name, each complete, from the tags tr-* and b2 trees; the last is tr-shelf10 without research/
import subprocess,os,sys,shutil,re
R,O=sys.argv[1:3]
def sh(*a,**k): return subprocess.run(a,cwd=R,capture_output=True,check=True,**k).stdout
def show(rev,p): return sh('git','show',rev+':'+p).decode('utf-8','surrogateescape')
def files(rev): return {l.split('\t')[1]:l.split()[2] for l in sh('git','ls-tree','-r',rev).decode().split('\n') if l}
M,T='origin/main','tr-shelf10'
FM,FT=files(M),files(T)
C='src/buster/compiler/'
LAYER=['src/buster/isa.h','src/tests/isa.c','src/samples/compiler/equiv/layer.tsv','src/tests/compiler/equiv_layer.c','src/tests/compiler/equiv_test.c','docs/commands/wavefront-kernels.md']
def swap(s,a,b,n=1):
    assert s.count(a)==n,(s.count(a),a[:100]); return s.replace(a,b)
def between(s,a,b): i=s.index(a); return s[i:s.index(b,i)]
tree={p:(M,p) for p in FM} # path -> (rev, path) or text
steps=[]
def step(n): steps.append((n,dict(tree)))
# 1: zeros in front of an aligned string
low=show(M,C+'lower.c'); th=show('tr-headers',C+'lower.c')
d=subprocess.run(['git','diff','-U3',M,'tr-headers','--',C+'lower.c'],cwd=R,capture_output=True,text=True).stdout
hunks=re.split(r'(?m)^(?=@@ )',d); keep=[h for h in hunks[1:] if re.search(r'rodata_str|wide_str|rodata_used|rodata_cap',h)]
print('padding: hunks',len(keep),'of',len(hunks)-1)
open('/dev/shm/pad.patch','w').write(hunks[0]+''.join(keep))
W='/dev/shm/ms_work'; os.makedirs(W+'/'+C,exist_ok=True); open(W+'/'+C+'lower.c','w').write(low)
r=subprocess.run(['patch','-p1','-i','/dev/shm/pad.patch'],cwd=W,capture_output=True,text=True); print(r.stdout.strip(),r.stderr.strip()); assert r.returncode==0
tree[C+'lower.c']=open(W+'/'+C+'lower.c').read(); tree[C+'lower_constant.c']=('tr-headers',C+'lower_constant.c'); step('padding')
# 2: the vector layer
for p in LAYER: tree[p]=(T,p)
step('layer')
# 3: headers on demand; what the later parts say in the guides and tests comes with them
for p in list(tree):
    if p not in FT: del tree[p]
for p in FT:
    if p.startswith('research/'): continue
    if p in LAYER: continue
    tree[p]=('tr-headers',p)
tree[C+'encode.c']=swap(show(M,C+'encode.c'),"The symbols themselves stay as they are, since those of a preamble serve the next unit as well.","The symbols themselves stay as they are.")
s=th
for a,b in (('eng->ctrl, (size_t)n_ctrl * sizeof(WfCtrlFrame)','eng->ctrl, sizeof(saved_ctrl)'),('eng->ctrl_cont_lbl, (size_t)n_ctrl * sizeof(uint32_t)','eng->ctrl_cont_lbl, sizeof(saved_cont)'),('eng->ctrl_leaves, (size_t)n_ctrl * sizeof(uint8_t)','eng->ctrl_leaves, sizeof(saved_leaves)'),
  ('saved_ctrl, (size_t)n_ctrl * sizeof(WfCtrlFrame)','saved_ctrl, sizeof(saved_ctrl)'),('saved_cont, (size_t)n_ctrl * sizeof(uint32_t)','saved_cont, sizeof(saved_cont)'),('saved_leaves, (size_t)n_ctrl * sizeof(uint8_t)','saved_leaves, sizeof(saved_leaves)')): s=swap(s,a,b)
a=between(s,'    // Save active control stack (bounded','    WfCtrlFrame saved_ctrl['); b=between(low,'    // Save active control stack and outer','    WfCtrlFrame saved_ctrl['); s=swap(s,a,b); tree[C+'lower.c']=s
G='docs/commands/'
pre=show(T,G+'wavefront-preprocessor.md'); mp=show(M,G+'wavefront-preprocessor.md')
com_t=between(pre,'The lexer\ntakes the tokens of 64 bytes up to','`wf_warp_directive_line` also joins an opener'); com_m=between(mp,'The lexer\ntakes comments that open and close','`wf_warp_directive_line` also joins an opener')
prereq=between(pre,"- **A call such as glibc's `__GNUC_PREREQ (4, 3)`**",'- **What doesn')
p0=swap(swap(pre,com_t,com_m),prereq,''); tree[G+'wavefront-preprocessor.md']=p0
tree[G+'wavefront-codegen.md']=(M,G+'wavefront-codegen.md')
thr=show(T,G+'wavefront-throughput.md'); small=between(thr,'A unit that a process compiles alone touches fewer pages','On the 9700X, cold paired `wf_bench --pair` after-itself ratios for head against base read\n0.986 on'); tree[G+'wavefront-throughput.md']=swap(thr,small,'')
fix=show(T,G+'wavefront-fixtures-code.md'); tree[G+'wavefront-fixtures-code.md']=swap(fix,'`wf_scan_addr_taken` (`&p->f`','`wf_scan_addr_taken_cold` (`&p->f`')
tree['src/samples/compiler/values/pointee_addr.c']=(M,'src/samples/compiler/values/pointee_addr.c')
opt_t=show(T,'src/tests/compiler/opt/opt.c'); tree['src/tests/compiler/opt/opt.c']=(M,'src/tests/compiler/opt/opt.c'); step('headers')
# 4: relocations and `({ })`
tree[C+'encode.c']=('tr-headers',C+'encode.c'); tree[C+'lower.c']=('tr-headers',C+'lower.c'); step('relas')
prev='tr-headers'
def part(n):
    global prev
    a,b=files(prev),files('tr-'+n)
    for p in b:
        if (p.startswith('src/buster/') or p=='src/tests/compiler/driver.c') and a.get(p)!=b[p]: tree[p]=('tr-'+n,p)
    prev='tr-'+n
for n in ('shuttle3','wake6','stride2','num2','flat1','press4','weft2','seed2','logic3','shelf10'):
    part(n)
    if n=='wake6':
        tree[G+'wavefront-fixtures-code.md']=(T,G+'wavefront-fixtures-code.md'); tree['src/samples/compiler/values/pointee_addr.c']=(T,'src/samples/compiler/values/pointee_addr.c')
        s=swap(opt_t,'    tile.semi_mask = tile.backing.semis;\n    tile.top_end_mask = tile.backing.ends;\n',''); tree['src/tests/compiler/opt/opt.c']=s
    if n=='stride2': p0=swap(p0,com_m,com_t); tree[G+'wavefront-preprocessor.md']=p0
    if n=='weft2': tree[G+'wavefront-codegen.md']=(T,G+'wavefront-codegen.md')
    if n=='logic3': tree[G+'wavefront-preprocessor.md']=(T,G+'wavefront-preprocessor.md')
    if n=='shelf10': tree[G+'wavefront-throughput.md']=(T,G+'wavefront-throughput.md'); tree['src/tests/compiler/opt/opt.c']=(T,'src/tests/compiler/opt/opt.c')
    step(n)
last={p:v for p,v in steps[-1][1].items()}; want={p for p in FT if not p.startswith('research/')}
print('paths beside the final tree:',sorted(set(last)^want)[:5])
bad=[p for p in want if (last[p] if isinstance(last[p],str) else show(*last[p]))!=show(T,p)]; print('files that differ from the final tree:',bad)
modes={l.split('\t')[1]:l.split()[0] for r in (M,T) for l in sh('git','ls-tree','-r',r).decode().split('\n') if l}
import json
out=[]
for i,(n,t) in enumerate(steps,1):
    env=dict(os.environ,GIT_INDEX_FILE=f'/dev/shm/ms_index'); subprocess.run(['git','read-tree','--empty'],cwd=R,env=env,check=True); lines=[]
    for p,v in t.items():
        h=sh('git','hash-object','-w','--stdin',input=v.encode('utf-8','surrogateescape')).decode().strip() if isinstance(v,str) else files_cache.setdefault(v[0],files(v[0]))[v[1]] if 'files_cache' in globals() else None
        if h is None: files_cache={v[0]:files(v[0])}; h=files_cache[v[0]][v[1]]
        lines.append(f'{modes[p]} {h}\t{p}')
    subprocess.run(['git','update-index','--index-info'],cwd=R,env=env,input='\n'.join(lines)+'\n',text=True,check=True); tr=subprocess.run(['git','write-tree'],cwd=R,env=env,capture_output=True,text=True,check=True).stdout.strip()
    out.append((n,tr)); print('%02d %-9s %s'%(i,n,tr))
json.dump(out,open(O,'w'))
