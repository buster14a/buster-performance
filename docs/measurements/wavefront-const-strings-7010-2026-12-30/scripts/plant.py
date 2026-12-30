import subprocess,shutil,os,sys
from concurrent.futures import ThreadPoolExecutor
S='/tmp/claude-0/s/848741719886/scratchpad'; T=S+'/wt-f'
C='src/buster/compiler/'
F=[('bzhi',C+'lower_constant.c','4u * left','4u * (at->reloc_count - i)'),
('name lost',C+'lower_constant.c','if (eng->cur_fn_name_sym != 0u && eng->syms[eng->cur_fn_name_sym].value >= to)','if (false)'),
('fast literal',C+'lower.c','            wf_const_string_placed(eng, tok_p, roff);\n',''),
('slow literal',C+'lower.c','            wf_const_string_placed(eng, tok_i, roff);\n',''),
('adjacent',C+'lower.c','        wf_const_string_placed(eng, p, roff);\n',''),
('wide',C+'lower.c','    wf_const_string_placed(eng, start, roff);\n',''),
('static',C+'lower_constant.c','        wf_const_string_placed(eng, start, off);\n',''),
('B1',C+'opt/b1.c','            wf_const_string_is_at(eng, start, BUSTER_WF_CE_SYM_IR | sym_id, 0u);\n','            ;\n'),
('burst image',C+'lower.c','const bool strings = !eng->const_image_open;','const bool strings = true;'),
('burst one',C+'lower.c','                        wf_const_string_placed(eng, np - (kinds[np - 1u] == WF_TOK_STR ? 1u : 2u), roff);\n',''),
('burst two',C+'lower.c','                                                    wf_const_string_placed(eng, np1 - (kinds[np1 - 1u] == WF_TOK_STR ? 1u : 2u), roff);\n',''),
('burst parens',C+'lower.c','(eng, np - (kinds[np - 1u] == WF_TOK_STR ? 1u : 2u), roff)','(eng, np - 1u, roff)'),
('statics begin',C+'opt/b1_sink.c','has_value ? wf_const_strings_begin_cold(eng, init_s, init_e) : eng->const_strings','eng->const_strings'),
('pop',C+'lower.c','        eng->const_strings = eng->constants->const_locals[eng->const_local_count].around;\n',''),
('hidden',C+'lower.c','    eng->const_strings = was.strings;\n',''),
('moved',C+'lower_constant.c','            s->at -= from;\n',''),
('own strings only',C+'lower_constant.c','eng->const_image_open && eng->tile == eng->const_strings.tile &&','eng->const_image_open &&'),
('no reset',C+'lower_constant.c','s->base = s->base == BUSTER_WF_CE_SYM_RODATA && s->at >= to ? 0u : s->base;','(void)s;'),
('not shared',C+'lower_constant.c','const bool noted = init == 0u || (tile == around.tile && init - around.from < around.size);','const bool noted = init == 0u;')]
def one(a):
    i,(name,f,x,y)=a; d='/dev/shm/p7/%d'%i; shutil.rmtree(d,ignore_errors=True); shutil.copytree(T+'/src/buster',d+'/src/buster'); s=open(d+'/'+f).read(); assert s.count(x)==1,(name,s.count(x)); open(d+'/'+f,'w').write(s.replace(x,y))
    cmd='''cd %s; mapfile -d '' -t z < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags); cd %s
for q in cc opt; do clang "${z[@]}" -O0 -w -DBUSTER_WF_CHECK_TABLES=1 -fno-strict-aliasing -fsigned-char -ffp-contract=off -fno-pie -Isrc src/buster/app/$q.c -o b-$q -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start 2>&1 | grep error | head -2; done
V=%s/src/samples/compiler/values; for q in "b-cc" "b-opt -O1 --opt-strict" "b-opt -O2 --opt-strict"; do ./$q -w -c $V/literal_place.c -o l.o >e 2>&1; r=$?; if [ $r = 0 ]; then clang -w -no-pie l.o $V/literal_place_main.c -o l; ./l > o 2>/dev/null; cmp -s o /dev/shm/p7/want && printf "same " || printf "FOUND "; else printf "FOUND(rc $r) "; fi; done'''%(T,d,T)
    r=subprocess.run(['bash','-c',cmd],capture_output=True,text=True); shutil.rmtree(d,ignore_errors=True); return name,(r.stdout+r.stderr[:200]).strip()
os.makedirs('/dev/shm/p7',exist_ok=True); open('/dev/shm/p7/want','wb').write(subprocess.run(['/dev/shm/k/lp'],capture_output=True).stdout)
with ThreadPoolExecutor(4) as ex:
    for n,r in ex.map(one,enumerate(F)): print('%-18s %s'%(n,r),flush=True)
