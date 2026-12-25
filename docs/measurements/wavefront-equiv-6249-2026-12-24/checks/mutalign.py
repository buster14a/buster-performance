# mutal.py: plants one mistake at a time in how the alignment of arrays is found (buster#6249); the self-test must notice each
import subprocess, shutil, os
S='/tmp/claude-0/s/784911910304/scratchpad'; T=S+'/arrays/tools/wavefront'; D='/dev/shm/mutal'
C='wf_equiv_clang.c'; R='wf_equiv_run.c'
M=[
('own-ignored',C,'const uint32_t own = l->variable != 0u ? eq_node_field(line, line + strcspn(line, "\\n"), ", align: ") / 8u : 0u;','const uint32_t own = 0u;'),
('own-only-most',C,'            l->align = own > l->align ? own : l->align;\n            l->most = type == UINT32_MAX ? 16u : type > l->align ? type : l->align;','            l->most = own > l->align ? own : type == UINT32_MAX ? 16u : type > l->align ? type : l->align;'),
('type-ignored',C,'const uint32_t type = f->tells ? eq_type_asks(f, l->variable) : UINT32_MAX;','const uint32_t type = f->tells && l->variable != 0u ? 0u : UINT32_MAX;'),
('unknown-is-usual',C,'l->most = type == UINT32_MAX ? 16u : type > l->align','l->most = type == UINT32_MAX ? l->align : type > l->align'),
('names-ignored',C,'const uint32_t align = i != 0u ? eq_node_field','const uint32_t align = i > 1u ? eq_node_field'),
('members-ignored',C,'&& (leaf || elements == 0u || eq_reach_node(f, elements, todo, &count));','&& (elements != UINT32_MAX);'),
('lists-ignored',C,'known = *at != \'!\' || eq_reach_node(f, (uint32_t)strtoul(at + 1, NULL, 10), todo, &count);','known = true;'),
('pointers-followed',C,'const bool leaf = memmem(line, (size_t)(end - line), "DW_TAG_pointer_type", 19u) != NULL || ','const bool leaf = '),
('never-looked',C,'i < f->locals.count && (f->asks || f->tells); i += 1u)','i < f->locals.count && false; i += 1u)'),
('told-only',C,'i < f->locals.count && (f->asks || f->tells); i += 1u)','i < f->locals.count && f->tells; i += 1u)'),
('untold-is-usual',C,'const uint32_t type = f->tells ? eq_type_asks(f, l->variable) : UINT32_MAX;','const uint32_t type = f->tells ? eq_type_asks(f, l->variable) : 0u;'),
('any-kind-tells',C,'"emissionKind: FullDebug", 23u) != NULL);','"emissionKind: ", 14u) != NULL);'),
('never-asks','wf_equiv.c','l->facts.asks = text == NULL || eq_may_align(text);','l->facts.asks = false;'),
('bits-for-bytes',C,'eq_node_field(line, end, ", align: ") / 8u : 0u; // the','eq_node_field(line, end, ", align: ") : 0u; // the'),
('usual-is-asked',C,'const uint32_t least = align > usual ? align : natural;','const uint32_t least = align >= usual ? align : natural;'),
('most-not-used',C,'const uint32_t most = k - from < count ? locals[k - from].most : 1u;','const uint32_t most = k - from < count ? locals[k - from].align : 1u;'),
('no-debug-info','wf_equiv.c','argv[n++] = !last && aligns ? "-g" : last','argv[n++] = last'),
('pair-not-told','wf_equiv.c','argv[n++] = pass == 1u ? "-g" : "-gline-tables-only"; // what asks','argv[n++] = pass == 1u ? "-g0" : "-gline-tables-only"; // what asks'),
]
def run(name):
    r=subprocess.run(f'cd {D}/tools/wavefront && clang -std=c17 -O1 -march=x86-64-v3 -maes -I{S}/arrays/src -fno-strict-aliasing -w wf_equiv.c -lm -o {D}/eq',shell=True,capture_output=True,text=True)
    if r.returncode: return 'does not compile: '+r.stderr[-300:]
    r=subprocess.run(f'{D}/eq --self-test',shell=True,capture_output=True,text=True,timeout=400)
    bad=[l for l in (r.stdout+r.stderr).split('\n') if l.startswith('wf_equiv:') and ' steps ' not in l]
    return 'NOT NOTICED' if r.returncode==0 else 'noticed      '+' | '.join(b[10:70] for b in bad[:3])
shutil.rmtree(D,ignore_errors=True); os.makedirs(D+'/tools'); shutil.copytree(T,D+'/tools/wavefront')
print('%-20s %s'%('as it is',run('')),flush=True)
n=0
import sys
for name,f,old,new in [m for m in M if len(sys.argv)<2 or m[0] in sys.argv[1:]]:
    p=f'{D}/tools/wavefront/{f}'; s=open(p).read(); assert s.count(old)==1,(name,s.count(old))
    open(p,'w').write(s.replace(old,new)); r=run(name); n+=r=='NOT NOTICED'; print('%-20s %s'%(name,r),flush=True); open(p,'w').write(s)
print(len(M),'mistakes,',n,'not noticed'); shutil.rmtree(D)
