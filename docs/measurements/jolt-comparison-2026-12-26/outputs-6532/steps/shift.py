import subprocess,sys,collections
def syms(b):
    r={}
    for l in subprocess.check_output(['nm','-S','-n',b],text=True).splitlines():
        f=l.split()
        if len(f)==4 and f[2] in 'tT': r[f[3]]=(int(f[0],16),int(f[1],16))
    return r
b,h=syms(sys.argv[1]),syms(sys.argv[2])
hot=['wf_eval_expr','wf_lower_function_body_fast','wf_lex_tile_core','wf_pp_expand_raw_to_tile','wf_encode_flush','wf_handle_directive','wf_warp_inactive_if']
print('shift of the hot functions:', {k:h[k][0]-b[k][0] for k in hot if k in b and k in h})
c=collections.Counter(h[k][0]-b[k][0] for k in b if k in h); print('all functions by shift:', c.most_common(8))
print('size changed:', [(k,h[k][1]-b[k][1]) for k in sorted(b,key=lambda k:b[k][0]) if k in h and h[k][1]!=b[k][1]])
print('new:', [(k,h[k][1],hex(h[k][0])) for k in h if k not in b]); print('gone:', [k for k in b if k not in h])
