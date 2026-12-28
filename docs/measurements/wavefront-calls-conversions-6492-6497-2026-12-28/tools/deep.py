import subprocess,os,glob,random
S=os.environ['S']; CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]; bad=n=0
E={'int':['7','7, 8','"abc"','&v','1.5'],'char*':['"abc"','5','0','&v'],'double':['1.5','7','"a"'],'long':['7','(long)&v'],'int*':['&v','&d','0','3'],'struct Z { int q, r; }':['1, 2','{ 1, 2 }','"a"']}
for depth in (14,15,16,17,18,20):
  for kind in ('struct','array','mixed'):
    for t,L in E.items():
      for e in L:
        for br in (False,True):
          d='int v; double d; '; inner=t+' m'
          if kind=='array': d+=(f'{t} a'+'[1]'*min(depth,8)+' = {') ; k=min(depth,8)
          else:
            pre=''
            for i in range(depth):
                pre+=f'struct S{i} {{ {inner}{"[1]" if kind=="mixed" and i%3==1 and i else ""}; int k{i}; }}; '; inner=f'struct S{i} m'
            d+=pre+f'struct S{depth-1} a = {{'; k=depth
          src=d+('{'*(k-1)+e+'}'*(k-1) if br else e)+'};\nint main(void) { unsigned h = 0; for (unsigned i = 0; i < sizeof a; i++) h = h * 31 + (i < sizeof(int) || !'+('1' if ('&' in e or '"' in e) else '0')+' ? ((unsigned char*)&a)[i] * '+('0' if ('&' in e or '"' in e) else '1')+' : 0); __builtin_printf("%u\\n", h); return 0; }\n'
          open(S+'/t/dp.c','w').write(src); r=[]
          for c in ([CL],[S+'/n1/buster-cc'],[S+'/n1/buster-opt','-O2']):
              q=subprocess.run(c+['-w','-c',S+'/t/dp.c','-o',S+'/t/dp.o'],capture_output=True,text=True)
              if q.returncode: r.append('refused'); continue
              subprocess.run([CL,S+'/t/dp.o','-o',S+'/t/dp']); r.append(subprocess.run([S+'/t/dp'],capture_output=True,text=True).stdout.strip())
          n+=1
          if len(set(r))>1: bad+=1; print(depth,kind,t,e,br,r) if bad<14 else None
print(n,'initializers',bad,'differ')
