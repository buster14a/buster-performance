import subprocess,os,shutil,concurrent.futures as cf
H=open('/tmp/base/host').read().split()
W='/dev/shm/route'; shutil.rmtree(W,ignore_errors=True)
P='src/buster/compiler/c_wavefront_pp.c'; I='src/buster/compiler/c_wavefront_intern.c'; L='src/buster/compiler/c_wavefront_lex.c'
M=[('none',P,None,None),
('AoS stack buffer',P,'BUSTER_LIKELY(w != 0u) ? wf_src_arena_copy_literal_cold(eng, buf, w, 0u) : wf_pp_stringify_long_cold','BUSTER_LIKELY(w != 0u) ? wf_src_arena_copy_literal_cold(eng, buf, w - 1u, 0u) : wf_pp_stringify_long_cold'),
('AoS long',P,'soff = length != 0u ? wf_src_arena_copy_literal_cold(eng, memory, length, 0u) : 0u;\n            free(memory);\n        }\n    }\n    *out_length','if (length != 0u) { memory[length / 2u] ^= 1u; } soff = length != 0u ? wf_src_arena_copy_literal_cold(eng, memory, length, 0u) : 0u;\n            free(memory);\n        }\n    }\n    *out_length'),
('SoA long',P,'result = length != 0u ? wf_src_arena_copy_literal_cold(eng, memory, length, 0u) : 0u;','if (length != 0u) { memory[length / 2u] ^= 1u; } result = length != 0u ? wf_src_arena_copy_literal_cold(eng, memory, length, 0u) : 0u;'),
('paste stack',P,'if (BUSTER_UNLIKELY(!wf_pp_paste_text_cold(eng, lhs, rhs, buf, 256u, &result)))','if (BUSTER_UNLIKELY(!wf_pp_paste_text_cold(eng, lhs, lhs, buf, 256u, &result)))'),
('paste long',P,'done = wf_pp_paste_text_cold(eng, lhs, rhs, memory, cap, &result);','done = wf_pp_paste_text_cold(eng, lhs, lhs, memory, cap, &result);'),
('fits off by the escapes',P,'w + 2u * sl + 8u <= cap','w + sl + 8u <= cap'),
('token cut unseen',P,'return sl + 16u < sp_cap && ','return '),
('__FILE__ count',P,"w += p[i] == '\\\\' || p[i] == '\"' ? 1u : 0u;","w += p[i] == '\"' ? 1u : 0u;"),
('name length',I,'while (BUSTER_UNLIKELY(l >= 255u) && wf_is_word_byte(src[l]))','while (false)'),
('dollar',L,"return wf_ident_char_lut[c] != 0u || c == '$';","return wf_ident_char_lut[c] != 0u;"),
('direct name cut',P,'fits = w + direct_len + 8u <= cap;','direct_len = direct_len < 1023u ? direct_len : 1023u; fits = w + direct_len + 8u <= cap;'),
]
def one(k):
    n,f,a,b=M[k]; t=W+'/%d'%k; shutil.copytree('/tmp/w3/src',t+'/src')
    if a:
        s=open(t+'/'+f).read(); assert s.count(a)==1,(n,s.count(a)); open(t+'/'+f,'w').write(s.replace(a,b))
    r=subprocess.run(['clang',*H,'-O0','-fno-strict-aliasing','-I'+t+'/src','/tmp/w3/tools/wavefront/wf_cc.c','-o',t+'/cc','-lm'],capture_output=True,text=True)
    if r.returncode: return n,'BUILD '+r.stderr[:300]
    r=subprocess.run([t+'/cc','-w','-c','/tmp/w3/tests/wavefront/values/long_tokens.c','-o',t+'/o.o'],capture_output=True,text=True)
    if r.returncode: return n,'found: refused/crash '+r.stderr[-60:].strip()
    subprocess.run(['clang',t+'/o.o','/tmp/w3/tests/wavefront/values/long_tokens_main.c','-o',t+'/o'])
    g=subprocess.run([t+'/o'],capture_output=True,text=True).stdout.split('\n'); w=open('/dev/shm/lt.ref').read().split('\n')
    d=sum(x!=y for x,y in zip(g,w))+abs(len(g)-len(w))
    return n,('found: %d lines differ'%d if d else 'same output')
with cf.ThreadPoolExecutor(4) as ex:
    for r in ex.map(one,range(len(M))): print(*r)
