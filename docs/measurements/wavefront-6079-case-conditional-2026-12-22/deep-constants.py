import subprocess
S='/tmp/claude-0/s/675215106676/scratchpad/'
F={'c ?: ones':lambda n:'0 ?: '*(n-1)+'(3 ?: '+'0 ?: '*n+'5) + 1','c ?: nest3':lambda n:'(2 ?: 0) + ('*n+'5'+')'*n,'casts':lambda n:'(int)-'*(2*n)+'5','c ?: chain':lambda n:'0 ?: '*n+'5','?: chain':lambda n:'0 ? 1 : '*n+'5','middle nest':lambda n:'1 ? '*n+'5'+' : 2'*n,'paren add':lambda n:'1 + ('*n+'5'+')'*n,'paren ?:':lambda n:'(0 ?: '*n+'5'+')'*n,'unary':lambda n:'-'.join(['']*(2*n+1)).replace('-','- ')+'5','sub right':lambda n:'9 - ('*n+'5'+')'*n,'prec':lambda n:'1 || 0 && 0 | 0 ^ 1 & 1 == 1 < 1 << 1 + 1 * '+'(0 ?: '*n+'5'+')'*n}
import ast
for k,f in F.items():
    for a in ['bin/main','bin/h4']:
        res=[]
        for n in [1,2,7,15,16,17,30,31,32,33,34,40,62,63,64,65,99,120,127,128,129,130,200,240,250]:
            e=f(n)
            open(S+'p/d.c','w').write('enum { V = %s };\nint v = V;\n'%e)
            subprocess.run(['clang','-w','-fbracket-depth=1000','-S','-o','-',S+'p/d.c'],stdout=open(S+'p/d.s','w'),check=True)
            t=open(S+'p/d.s').read(); w=int(t.split('.long\t')[1].split()[0]) if '.long' in t else 0
            r=subprocess.run([S+a,'-w','-c',S+'p/d.c','-o',S+'p/d.o'],capture_output=True,text=True)
            if r.returncode: res.append('R'); continue
            o=subprocess.run(['objdump','-s','-j','.data',S+'p/d.o'],capture_output=True,text=True).stdout.split('\n')
            g=int.from_bytes(bytes.fromhex(o[4].split()[1]),'little',signed=True) if len(o)>4 else 0
            res.append('.' if g==w else 'X')
        print('%-12s %-18s %s'%(k,a[4:],''.join(res)))
