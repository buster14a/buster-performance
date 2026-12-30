import re,subprocess,os,sys,shutil
from concurrent.futures import ThreadPoolExecutor
S='/tmp/claude-0/s/848741719886/scratchpad'; W=S+'/wt-o2'; B='src/buster/compiler/'
F=[
('zeros of a split structure',B+'opt/b1_sink.c',"if ((in.written >> (sp != NULL ? sp->off[k] : 0u) & 1u) != 0u)","if (true)"),
('written mask of one byte',B+'opt/b1_sink.c',"in->written |= _bzhi_u32(UINT32_MAX, wf_type_byte_size(fc->eng, t.word)) << (uint32_t)off;","in->written |= 1u << (uint32_t)off;"),
('taken back stays written',B+'opt/b1_sink.c',"in->written &= ~(_bzhi_u32(UINT32_MAX, size) << (uint32_t)off);","(void)off, (void)size;"),
('lanes not settled',B+'opt/b1_sink.c',"    wf_sink_init_end_vector(in);\n    if (in->gathers)","    if (in->gathers)"),
('lane that had a value',B+'opt/b1_sink.c'," && item->rep.n == 0u && fr->seen_hi == 0u &&"," && item->rep.n == 0u &&"),
('range copies one less',B+'opt/b1_sink.c',"for (uint32_t done = 1u; done < total && size != 0u","for (uint32_t done = 2u; done < total && size != 0u"),
('value in one element of a range',B+'opt/b1_sink.c',"for (uint32_t k = total; k > 0u && wf_b1_ok(fc); k -= 1u)\n","for (uint32_t k = total > 1u ? 1u : total; k > 0u && wf_b1_ok(fc); k -= 1u)\n"),
('volatile of an open aggregate',B+'opt/b1_sink.c',"if (BUSTER_UNLIKELY((around & BUSTER_WF_TYPE_VOLATILE) != 0u))","if (false)"),
('packed run as bytes',B+'opt/b1_sink.c',"wf_store_raw_bytes_scalar_array(image, size, item->bytes, item->count);","memcpy(image, item->bytes, item->count);"),
('zeros go although a member has none',B+'opt/b1_sink.c',"in->filled && wf_b1_ok(fc) && fc->ssa->cur_bb == in->fill_bb","in->filled && wf_b1_ok(fc)"),
('no copy beside for a loop',B+'opt/b1_sink.c',"const bool again = BUSTER_UNLIKELY(fc->lbl_count != 0u) && size != 0u && wf_jump_copy_cold(eng, p, limit);","const bool again = false;"),
('const objects not dropped',B+'opt/b1_sink.c',"        wf_const_locals_drop(eng);\n",""),
('static const without its IR base',B+'opt/b1_sink.c',"wf_note_const_local_cold(eng, v_id, whole, init_s, init_e, base);","wf_note_const_local_cold(eng, v_id, whole, init_s, init_e, 0u);"),
('constant_p of any variable',B+'opt/b1_sink.c',"known = op == WF_IR_OP_ICONST || op == WF_IR_OP_FCONST;","known = true;"),
('constant_p of none',B+'opt/b1_sink.c',"known = op == WF_IR_OP_ICONST || op == WF_IR_OP_FCONST;","known = false;"),
('choose_expr the other',B+'opt/b1_sink.c',"        out = wf_sink_eval_part(sink, s, e);\n        if (other_s > s)","        out = wf_sink_eval_part(sink, other_s, other_e);\n        if (other_s > s)"),
('text not repeated',B+'opt/b1_sink.c',"        wf_sink_init_copy(in, item->off, size, &item->rep, mfl);\n",""),
('large vector as lanes',B+'opt/b1_sink.c',"in.ptr = large ? wf_b1_vec_open(fc, &t) : BUSTER_WF_IR_VAL_NONE;","in.ptr = BUSTER_WF_IR_VAL_NONE;"),
('offsetof without its indexes',B+'opt/b1_sink.c',"for (uint32_t i = 0u; i < count && wf_b1_ok(fc); i += 1u)\n    {\n        const WfB1Val index","for (uint32_t i = 1u; i < count && wf_b1_ok(fc); i += 1u)\n    {\n        const WfB1Val index"),
]
flags=subprocess.run("BUSTER_HOST_ARCH=vector ./build.sh print-host-flags",shell=True,cwd=W,capture_output=True).stdout.split(b'\0')
flags=[f.decode() for f in flags if f]
V=W+'/src/samples/compiler/values'
subprocess.run(['clang','-w','-c',V+'/init_variables_main.c','-o','/dev/shm/ivm.o'],check=True)
ref=open('/dev/shm/iv.ref').read()
def one(a):
    n,(name,f,old,new)=a; d='/dev/shm/pl%d'%n; shutil.rmtree(d,ignore_errors=True)
    subprocess.run(['cp','-r',W+'/src',d],check=True)
    s=open(W+'/'+f).read()
    if s.count(old)!=1: return '%-40s ANCHOR %d'%(name,s.count(old))
    open(d+'/'+f[4:],'w').write(s.replace(old,new))
    c=['clang']+flags+['-O0','-fno-strict-aliasing','-fsigned-char','-ffp-contract=off','-w','-Isrc'.replace('src',d)]
    r=subprocess.run(c+[d+'/tests/compiler/opt/b1.c','-o',d+'/b1t','-lm'],capture_output=True,text=True)
    r2=subprocess.run(c+['-fno-pie',d+'/buster/app/opt.c','-o',d+'/opt','-static','-Wl,--wrap=__register_frame_info','-Wl,--wrap=__deregister_frame_info','-Wl,-e,wf_cc_start'],capture_output=True,text=True)
    if r.returncode or r2.returncode: out='%-40s BUILD %s'%(name,(r.stderr+r2.stderr)[:200])
    else:
        t=subprocess.run([d+'/b1t'],capture_output=True,text=True,errors='replace',cwd=d); bad=[l.split(']')[0].replace('FAIL [','') for l in (t.stdout+t.stderr).split('\n') if 'FAIL' in l]
        v=[]
        for l in ('-O1','-O2'):
            strict='--opt-strict'
            q=subprocess.run([d+'/opt',l,strict,'-w','-c',V+'/init_variables.c','-o',d+'/iv.o'],capture_output=True,text=True)
            q=q.returncode or subprocess.run(['clang',d+'/iv.o','/dev/shm/ivm.o','-o',d+'/iv']).returncode
            if q: v.append(l+' fails'); continue
            try: x=subprocess.run([d+'/iv'],capture_output=True,text=True,timeout=5).stdout
            except subprocess.TimeoutExpired: x='timeout'
            if x!=ref: v.append(l+' differs')
        out='%-40s b1: %s | fixture: %s'%(name,sorted(set(bad))[:4] or '-',v or '-')
    shutil.rmtree(d,ignore_errors=True); return out
with ThreadPoolExecutor(4) as ex:
    for l in ex.map(one,[(i,x) for i,x in enumerate(F) if len(sys.argv)<2 or re.search(sys.argv[1],x[0])]): print(l,flush=True)
