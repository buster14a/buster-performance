import subprocess
S='/tmp/claude-0/s/675215106676/scratchpad/'
F={'dbl 1 ?:':('double',lambda n:'(1.5 ?: 2) + '+'0.0 ?: '*n+'5.5'),'dbl cast':('double',lambda n:'(double)'*n+'5.5'),'dbl mix':('double',lambda n:'1.0 + (0 ? 2.5 : 0.0 ?: '*n+'5'+')'*n),'dbl 0 ?:':('double',lambda n:'0 ?: '*n+'5.5'),'dbl (3 ?:':('double',lambda n:'1.0 + (0 ?: '*n+'5.5'+')'*n),'dbl 1+(':('double',lambda n:'1.0 + ('*n+'5'+')'*n),'dbl ?::':('double',lambda n:'0 ? 1.0 : '*n+'5'),'ptr 0 ?:':('int*',lambda n:'0 ?: '*n+'&arr[2]'),'ptr (':('int*',lambda n:'(0 ?: '*n+'arr'+') + 1'*n),'ptr ?::':('int*',lambda n:'0 ? 0 : '*n+'arr')}
for k,(t,f) in F.items():
    for a in ['main','h4']:
        res=''
        for n in [1,2,5,14,15,16,17,30,31,32,33,60,63,64,65,85,86,100,126,127,128,140,200]:
            open(S+'p/d.c','w').write('int arr[200] = {1, 2, 3, 4};\n%s v = %s;\n'%(t,f(n))); g=[]
            for c in [['clang','-fbracket-depth=999'],[S+'bin/'+a]]:
                r=subprocess.run(c+['-w','-c',S+'p/d.c','-o',S+'p/d.o'],capture_output=True,text=True)
                if r.returncode: g.append('R'); continue
                if t=='double': g.append(subprocess.run('objdump -s -j .data '+S+'p/d.o | tail -n +5 | cut -c6-42 | tr -d " \\n" | grep -o "[0-9a-f]*$" | tail -c 60; nm '+S+'p/d.o | grep " v"',shell=True,capture_output=True,text=True).stdout)
                else: g.append(subprocess.run('objdump -r -j .data '+S+'p/d.o | grep R_X86 | sed "s/.*R_X86_64_64 *//"',shell=True,capture_output=True,text=True).stdout.replace('.data','arr'))
            res+='R' if g[1]=='R' else '.' if (t!='double' and g[0]==g[1]) or (t=='double' and g[0].split()[0][-16:]==g[1].split()[0][-16:]) else 'X'
        print('%-10s %-5s %s'%(k,a,res))
