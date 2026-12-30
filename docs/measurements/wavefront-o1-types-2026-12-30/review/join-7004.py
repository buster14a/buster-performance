# join7004.py: resolves the conflicts of O1 with #7004 in the tree at argv[1], whose files have diff3 markers. ORDER: O1 is "ours".
import sys,re
R=sys.argv[1]+'/'; C='src/buster/compiler/'
def ours(f):
    s=open(R+f).read(); s,n=re.subn(r'<<<<<<< [^\n]*\n(.*?)\|\|\|\|\|\|\| [^\n]*\n.*?>>>>>>> [^\n]*\n',lambda m:m[1],s,flags=re.S); print(f,n); open(R+f,'w').write(s)
def ed(f,reps):
    s=open(R+f).read()
    for a,b in reps:
        assert s.count(a)==1,(f,s.count(a),a[:100]); s=s.replace(a,b)
    open(R+f,'w').write(s)
for f in ('lower.c','opt/b1_c17.c','opt/b1_sink.c'): ours(C+f)
ed(C+'lower.c',[('''    eng->decl_is_tls = false;
    eng->decl_req_align = 0u;
    // The enclosing function's own attributes were taken when it was declared; the hook reads the other fields only
''','''    eng->decl_is_tls = false;
    eng->decl_req_align = 0u;
    eng->decl_alignas = 0u;
    eng->decl_has_alignas = false;
    // The enclosing function's own attributes were taken when it was declared; the hook reads the other fields only
''')])
import subprocess
open(R+C+'opt/b1_c17.c','w').write(subprocess.run(['git','-C',R,'show','HEAD:'+C+'opt/b1_c17.c'],capture_output=True,text=True,check=True).stdout)
# The engine's readers leave what `_Alignas` asks for beside the alignment; B1 hands each declarator the specifiers' and checks it as -O0 does.
ed(C+'opt/b1_c17.c',[('    fc->decl_align = eng->decl_req_align;\n','    fc->decl_align = eng->decl_req_align;\n    fc->decl_alignas = eng->decl_alignas;\n'),
('    eng->decl_req_align = align;\n','    eng->decl_req_align = align;\n    eng->decl_alignas = alignas_val;\n'),
('static WfB1dDeclarator wf_b1d_parse_declarator(WfB1FnCtx* fc, WfType base, uint32_t align, uint32_t* pos_io, uint32_t limit)','static WfB1dDeclarator wf_b1d_parse_declarator(WfB1FnCtx* fc, WfType base, uint32_t align, uint32_t alignas_val, uint32_t* pos_io, uint32_t limit)'),
('// The declarator at *POS_IO behind specifiers of type BASE that asked for ALIGN.\n','// The declarator at *POS_IO behind specifiers of type BASE that asked for ALIGN, and with `_Alignas` for ALIGNAS_VAL.\n'),
('    uint32_t words; // WfSpecWord\'s\n','    uint32_t words; // WfSpecWord\'s\n    uint32_t alignas_val;\n'),
('        .words = words,\n','        .words = words,\n        .alignas_val = fc->decl_alignas,\n')])
ed(C+'opt/b1_sink.c',[('wf_b1d_parse_declarator(fc, ds->type, spec_align, &p, body_end)','wf_b1d_parse_declarator(fc, ds->type, spec_align, ds->alignas_val, &p, body_end)'),
('            uint32_t split = 0u;\n            const uint16_t mfl = wf_b1_type_mfl(eng, wf_type_make(v_wty, v_code));\n','            if (BUSTER_UNLIKELY(fc->decl_alignas != 0u))\n            {\n                wf_check_alignas_strict_cold(eng, fc->decl_alignas, fc->decl_align, wf_type_make(v_wty, v_code));\n            }\n            uint32_t split = 0u;\n            const uint16_t mfl = wf_b1_type_mfl(eng, wf_type_make(v_wty, v_code));\n'),
('            if ((ds.words & (WF_SPEC_FUNCTION | WF_SPEC_STORAGE)) != 0u)\n','            if ((ds.words & (WF_SPEC_FUNCTION | WF_SPEC_STORAGE | WF_SPEC_ALIGNAS)) != 0u)\n')])
ed(C+'opt/b1.c',[('    bool decl_has_alignas; // whether the current attribute run contained `_Alignas(...)`\n',''),('    fc->decl_has_alignas = false;\n','')])
