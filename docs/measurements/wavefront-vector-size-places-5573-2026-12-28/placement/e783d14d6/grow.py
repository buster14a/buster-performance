import subprocess,sys
def syms(p):
    d={}
    for l in subprocess.run(['llvm-nm','-S','-n','--defined-only',p],capture_output=True,text=True).stdout.split('\n'):
        f=l.split()
        if len(f)==4 and f[2] in 'tTwW': d[f[3]]=(int(f[0],16),int(f[1],16))
    return d
b,h=syms(sys.argv[1]),syms(sys.argv[2]); H=['wf_dm_walk_cold','wf_eval_expr','wf_lower_function_body_fast','wf_lex_tile_core','wf_encode_flush','wf_handle_directive']
print('text ends base %x head %x'%(max(a+s for a,s in b.values()),max(a+s for a,s in h.values())))
for n in H: print('  %-30s base %x head %x moved %+d'%(n,b[n][0],h[n][0],h[n][0]-b[n][0]))
front=min(b[n][0] for n in H)
new=[(h[n][1],n,h[n][0]) for n in h if n not in b]; gone=[(b[n][1],n,b[n][0]) for n in b if n not in h]; diff=[(h[n][1]-b[n][1],n,h[n][0]) for n in h if n in b and h[n][1]!=b[n][1]]
hf=min(h[n][0] for n in H)
print('first hot function at',hex(front),hex(hf))
print('in front: new %d bytes in %d, gone %d in %d, changed %+d in %d'%(sum(x[0] for x in new if x[2]<hf),sum(x[2]<hf for x in new),sum(x[0] for x in gone if x[2]<front),sum(x[2]<front for x in gone),sum(x[0] for x in diff if x[2]<hf),sum(x[2]<hf for x in diff)))
for t,l in (('new',new),('gone',gone),('changed',diff)):
    for s,n,a in sorted(l,key=lambda x:-abs(x[0]))[:int(sys.argv[3]) if len(sys.argv)>3 else 30]: print('  %-8s %+6d %x %s %s'%(t,s,a,'front' if a<(front if t=='gone' else hf) else 'BEHIND',n))
