from pathlib import Path
import subprocess as sp
repo=Path('/tmp/buster-2829-programs')
def addr(file):
    return {s[2]:int(s[0],16) for l in sp.check_output(['nm','-n',file],text=True).splitlines() if len(s:=l.split())==3}
objs='lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua'.split()
rows=[]
for arch in ['znver5','x86-64']:
    for side in ['base','head']:
        o=repo/f'{side}-{arch}'
        for pad in range(0,64,16):
            asm=Path(f'pad-{pad}.s')
            asm.write_text(f'.text\n.p2align 6\n.fill {pad},1,0x90\n.section .note.GNU-stack,"",@progbits\n')
            po=asm.with_suffix('.o')
            sp.run(['clang','-c',asm,'-o',po],check=True)
            exe=f'lua-{arch}-{side}-{pad}'
            sp.run(['clang','-no-pie',po,*[o/(n+'.o') for n in objs],'-lm','-ldl','-o',exe],check=True)
            aa=addr(exe)
            rows.append([arch,side,pad,aa['luaV_execute'],aa['main'],exe])
            for name in ['arithmetic','calls','tables','strings','closures']:
                actual=sp.check_output(['./'+exe,repo/'scripts'/f'{name}.lua'])
                assert actual==(repo/'ref'/f'{name}-clang0.out').read_bytes()
for arch in ['znver5','x86-64']:
 for side in ['base','head']:
    my=[r for r in rows if r[:2]==[arch,side]]
    assert {r[3]%64 for r in my}=={0,16,32,48},my
Path('addresses.tsv').write_text('target\tside\tpad\tvm_address_hex\tmain_address_hex\timage\n'+''.join(f'{a}\t{s}\t{p}\t{v:x}\t{m:x}\t{e}\n' for a,s,p,v,m,e in rows))
Path('builds.sh').write_text(''.join(f"builds_{a.replace('-','_')}+=(--build {s}-{v%64} \"$PWD/{e}\")\n" for a,s,p,v,m,e in sorted(rows,key=lambda r:(r[0],r[3]%64,r[1]))))
