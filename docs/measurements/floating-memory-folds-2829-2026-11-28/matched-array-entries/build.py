from pathlib import Path
import subprocess as s,shutil
src=Path('/tmp/buster-2829-rmw/compare')
def run(*args): s.run(args,check=True)
def symbols(p):
 return {v[2]:int(v[0],16) for l in s.check_output(['nm','-g',p],text=True).splitlines() if len(v:=l.split())==3 and v[1]=='T'}
receipts=Path('receipts');receipts.mkdir(exist_ok=True)
for arch in ['znver5','x86-64']:
 objects={}
 for variant in ['base_default','head_default','base_unroll','head_unroll']:
    inp=src/(arch+'-'+variant+'.o')
    for sym,offset in symbols(inp).items():
        assert sym.startswith(variant+'_k_')
        obj=Path(arch+'-'+sym+'.o')
        run('objcopy','--keep-global-symbol='+sym,inp,obj)
        objects[sym]=(obj,offset)
 assert len(objects)==100
 for pad in [0,16,32,48]:
    args=[]
    for sym,(obj,offset) in sorted(objects.items()):
        gap=(pad-offset)%64
        p=Path(f'pad-{gap}.o')
        if not p.exists():
            asm=p.with_suffix('.s')
            asm.write_text(f'.text\n.p2align 6\n.fill {gap},1,0x90\n.section .note.GNU-stack,"",@progbits\n')
            run('clang','-c',asm,'-o',p)
        args.extend([p,obj])
    exe=Path(f'bench-{arch}-{pad}')
    run('clang','-no-pie',src/'joint.o',*args,'-lm','-o',exe)
    ss=symbols(exe)
    assert all(ss[k]%64==pad for k in objects)
    (receipts/f'{arch}-{pad}.address').write_text(''.join(f'{ss[k]:x}\t{k}\n' for k in sorted(objects)))
    data=s.check_output(['./'+str(exe),'verify'],text=True)
    expected={r[0]:r[-1] for l in (src/f'reference-{arch}.tsv').read_text().splitlines() if (r:=l.split())}
    rows=[l.split() for l in data.splitlines()]
    assert len(rows)==100 and all(expected[r[2]]==r[-1] for r in rows)
    (receipts/f'{arch}-{pad}.verify').write_text(data)
 shutil.copyfile(src/f'reference-{arch}.tsv',f'reference-{arch}.tsv')
