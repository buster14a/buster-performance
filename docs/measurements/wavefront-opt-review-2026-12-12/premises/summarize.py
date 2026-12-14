import re, sys
s=open(sys.argv[1]).read()
funcs=re.split(r'\n(?=[A-Za-z_]\w*:\s)', s)
pat=re.compile(r'v?(gf2p8|pternlog|pcompress|popcnt|pclmul|pconflict|pshufb|permi2|permb|permt2|pgather|gather|fmadd|fnmadd|fmsub|pcmpeqb|pcmpub|pcmpneqb|ptestn|kortest|ktest|tzcnt|lzcnt|bsf|bswap|crc32|mulx|pmull|psadbw|kmov|pexpand|mulss|mulps|addss|addps|pminu|pmaxu|blsr|div|idiv|cmov|vpbroadcast|pmovzx|padd|psll|psrl|jmp|movb|loop)')
for f in funcs:
    m=re.match(r'([A-Za-z_]\w*):', f)
    if not m: continue
    name=m.group(1)
    if not name.startswith(tuple(sys.argv[2:]) if len(sys.argv)>2 else 'p'): continue
    body=f.split('.cfi_endproc')[0]
    ins=[l.strip() for l in body.split('\n') if l.startswith('\t') and l.strip() and not l.strip().startswith('.')]
    mn={}
    for l in ins:
        op=l.split()[0]
        mn[op]=mn.get(op,0)+1
    width='zmm' if 'zmm' in body else ('ymm' if 'ymm' in body else ('xmm' if 'xmm' in body else 'gpr'))
    interesting=[k for k in mn if pat.match(k) and not k.startswith('jmp')]
    print(f"{name:18s} insns={len(ins):4d} widest={width}  " + ', '.join(f"{k}:{mn[k]}" for k in sorted(interesting)))
