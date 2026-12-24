#!/usr/bin/env python3
# sitecov.py SECONDS SEED: which places that raise an error in buster-wf-cc my invalid units reach. Writes sites.covered and sites.missed.
import sys,subprocess,re,os,random,time,glob,multiprocessing as mp,collections
S='/tmp/claude-0/s/895168080754/scratchpad'; CC=S+'/bin/site-cc'; D=S+'/sc'; os.makedirs(D,exist_ok=True); secs=float(sys.argv[1]); seed=int(sys.argv[2])
HELP=set('wf_new_struct_sid wf_paren_depth_fail_cold wf_brace_depth_fail_cold wf_complex_spec_type_cold wf_str_adj_check_cold wf_init_paren_str_cold wf_eval_const_expr_typed_cold wf_eval_const_expr_cold wf_check_sizeof_constant wf_note_fn_align_cold wf_ty_mode_cold wf_call_count_check_cold wf_sizeof_struct_cold wf_func_name_bind_cold wf_place_goto_label_cold wf_check_goto_labels_cold wf_elided_frame_ok_cold wf_type_pfx_add wf_type_frame_room_cold wf_cast_invalid_cold wf_eval_global_float_cold wf_eval_global_lit_finish_cold wf_cleanup_push_cold wf_register_sym_alias_cold wf_req_align_check_cold wf_req_align_expr_cold wf_attr_refuse_cold wf_vla_size_slot_cold wf_cx_real_kind wf_asm_x87_unary_cold'.split())
def units():
    for name in ('errmat','lazymat','bimat'):
        ns={}; src=open(f'{S}/tools/{name}.py').read().split("if __name__=='__main__':")[0]; av=sys.argv; sys.argv=[name,'a','b']; exec(src,ns); sys.argv=av
        for u in ns['units']():
            if name=='errmat': yield 'errmat '+u[0],errmat_text(ns,u)
            elif name=='lazymat': yield 'lazymat '+u[0],u[1]
            else: yield 'bimat '+u[0],ns['PRE']+f'long tst(void) {{ {u[1]} return 0; }}\n'
def body():
    src=open(S+'/tools/bodyunits.py').read().split("if __name__=='__main__':")[0]; ns={}; av=sys.argv; sys.argv=['b','a','b']; exec(src,ns); sys.argv=av
    for n,b in ns['units'](): yield 'body '+n,ns['full'](n,b)
    src=open(S+'/tools/limits.py').read().split("if __name__=='__main__':")[0]; ns={}; exec(src,ns)
    for n,u in ns['U'].items(): yield 'limit '+n,u
    for f in glob.glob(S+'/t/*.c'): yield 't '+os.path.basename(f),open(f,errors='replace').read()
def errmat_text(ns,u):
    return ns['PRE']+(f'{u[2]} tst(void) {{ {u[1]} return 0; }}\n' if u[2]!='void' else f'void tst(void) {{ {u[1]} }}\n')
def suite():
    for f in glob.glob(S+'/proto/tests/wavefront/diag/*.txt')+glob.glob(S+'/proto/tests/wavefront/names/*.txt')+glob.glob(S+'/proto/tests/wavefront/references/*.txt'):
        for i,l in enumerate(open(f,encoding='utf-8',errors='replace')):
            l=l.rstrip('\n')
            if l and l[0]!='#' and '|' in l: yield f'{os.path.basename(f)}:{i+1}',l.split('|')[-1].replace('\\n','\n')
def run(p):
    r=subprocess.run([CC,'-w','-c',p,'-o',p+'.o'],capture_output=True,text=True,errors='replace'); m=re.search(r'^SITE (.*)$',r.stderr,re.M)
    return tuple(int(x,16) for x in m.group(1).split()) if m else None
def work(x):
    n,(name,u)=x; p=f'{D}/{os.getpid()}.c'; open(p,'w',encoding='utf-8').write(u); return name,u,run(p)
def fuzz(k):
    src=open(S+'/tools/mutfuzz.py').read(); ns={}; av=sys.argv; sys.argv=['x','a','b','1','1',D+'/mf']; exec(src.split("def run(")[0],ns); sys.argv=av
    rnd=random.Random(seed*1000+k); end=time.time()+secs; out={}; n=0; p=f'{D}/f{k}.c'; TOK=ns['TOK']; extra=ns['extra']
    while time.time()<end:
        f=rnd.choice(ns['src']); t=open(f,errors='replace').read(); toks=[]; pos=0; cont=False
        for l in t.split('\n'):
            d=cont or l.lstrip().startswith('#'); cont=d and l.endswith('\\')
            if not d: toks+=[(pos+m.start(),pos+m.end()) for m in TOK.finditer(l)]
            pos+=len(l)+1
        if len(toks)<8: continue
        names=list({t[a:b] for a,b in toks if re.match(r'[A-Za-z_]',t[a:b])}); i=rnd.randrange(len(toks)-1); a,b=toks[i]; c,d=toks[i+1]; w=rnd.choice(names if rnd.random()<.4 else extra); x=rnd.random()
        u=t[:a]+' '+t[b:] if x<.25 else t[:b]+' '+t[a:b]+t[b:] if x<.4 else t[:a]+t[c:d]+t[b:c]+t[a:b]+t[d:] if x<.5 else t[:a]+w+' '+t[b:] if x<.8 else t[:b]+' '+w+' '+t[b:]
        open(p,'w').write(u); n+=1; r=subprocess.run([CC,'-w','-I'+os.path.dirname(f),'-c',p,'-o',p+'.o'],capture_output=True,text=True,errors='replace'); m=re.search(r'^SITE (.*)$',r.stderr,re.M)
        if m:
            ch=tuple(int(x,16) for x in m.group(1).split()[:8])
            if ch not in out: out[ch]=(os.path.basename(f)+f' {i}',u[max(0,a-60):b+60])
    return n,out
if __name__=='__main__':
    dis=subprocess.run(['objdump','-d','--no-show-raw-insn',CC],capture_output=True,text=True).stdout.split('\n'); sites={}; fn=''; pend=None
    for l in dis:
        m=re.match(r'^[0-9a-f]+ <(.+)>:$',l)
        if m: fn=m.group(1); pend=None; continue
        m=re.match(r'^\s+([0-9a-f]+):\s+(\S+)\s*(.*)$',l)
        if not m: continue
        if pend: sites[int(m.group(1),16)]=pend; pend=None
        if m.group(2) in('call','callq'):
            t=re.search(r'<([^>+]+)>',m.group(3))
            if t and (re.match(r'wf_fail_\w+$',t.group(1)) or t.group(1) in HELP): pend=(fn,t.group(1))
    print(len(sites),'places raise an error'); cov=collections.defaultdict(list)
    todo=list(units())+list(suite())+list(body())
    with mp.Pool(4) as pool:
        for name,u,ch in pool.imap_unordered(work,enumerate(todo),chunksize=64):
            for a in ch or (): 
                if a in sites and len(cov[a])<3: cov[a].append((name,u[-200:]))
        n=0
        for k,out in pool.imap_unordered(fuzz,range(4)):
            n+=k
            for ch,ex in out.items():
                for a in ch:
                    if a in sites and len(cov[a])<3: cov[a].append(('mutant '+ex[0],ex[1]))
    print(len(todo),'units and',n,'mutants reach',len(cov))
    al=sorted(sites); o=subprocess.run(['addr2line','-e',CC],input='\n'.join(hex(a-1) for a in al),capture_output=True,text=True).stdout.split('\n')
    src={}
    with open(S+'/sites.missed','w') as f,open(S+'/sites.covered','w') as g:
        for a,l in zip(al,o):
            l=re.sub(r' \(disc.*','',l); p,_,ln=l.rpartition(':'); ln=int(ln) if ln.isdigit() else 0
            if p not in src: src[p]=open(p,errors='replace').read().split('\n') if os.path.exists(p) else []
            t=src[p][ln-1].strip()[:150] if 0<ln<=len(src[p]) else ''; row=f'{os.path.basename(p)}:{ln}\t{sites[a][0]}\t{sites[a][1]}\t{t}'
            (g if a in cov else f).write(row+('\t'+' ## '.join(x[0] for x in cov[a]) if a in cov else '')+'\n')
