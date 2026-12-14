from pathlib import Path
import re, subprocess as sp
q=Path('/tmp/buster-3479-groups'); r=Path('/tmp/buster-3479-distance')
def run(*a):sp.run(a,check=True)
def out(*a):return sp.check_output(a,text=True)
def rows(path):
 text=out('objdump','-d','--no-show-raw-insn','-Mintel','--disassemble=k_i32_to_f32',str(path))
 res=[]
 for line in text.splitlines():
  m=re.match(r'\s*([\da-f]+):\s+(\w+)\s*(.*)$',line)
  if m:
   addr,op,arg=m.groups();res.append([addr,op,re.sub(r'^([a-f0-9]+) <[^>]+>$',r'.L\1',arg)])
 return res
emitted=rows(q/'znver5.o'); scalar=rows(r/'scalar-znver5.o')
assert [a[1] for a in emitted[:6]]==['xor','cmp','jae','mov','jmp','mov']
modes=['scalar','group','zero_first','size_first']
for mode in modes:
 if mode in ('group','scalar'):
  o=q/'znver5.o' if mode=='group' else r/'scalar-znver5.o'
  run('objcopy','--keep-global-symbol=k_i32_to_f32',str(o),mode+'.local.o')
  run('objcopy','--redefine-sym','k_i32_to_f32='+mode,mode+'.local.o',mode+'.o')
 else:
  assert [op for _,op,_ in scalar]==['xor','jmp','vxorps','vcvtsi2ss','vmulss','vmovss','add','cmp','jb','ret']
  body=''.join(f'.L{a}:\n {op} {args}\n' for a,op,args in emitted)
  size="cmp rdx,3\n ja .L"+emitted[0][0]+"\n"
  zero="test rdx,rdx\n jz .Lshort_done\n"
  code=(zero+size if mode=='zero_first' else size+zero)
  for i in range(3):
   code+=f'vxorps xmm1,xmm1,xmm1\n vcvtsi2ss xmm1,xmm1,DWORD PTR [rsi+{4*i}]\n vmulss xmm1,xmm1,xmm0\n vmovss DWORD PTR [rdi+{4*i}],xmm1\n'
   if i<2:code+=f'cmp edx,{i+1}\n je .Lshort_done\n'
  code+='.Lshort_done:\n ret\n'+body
  Path(mode+'.s').write_text(f'.intel_syntax noprefix\n.text\n.globl {mode}\n.type {mode},@function\n{mode}:\n{code}.size {mode},.-{mode}\n.section .note.GNU-stack,"",@progbits\n')
  run('clang','-c',mode+'.s','-o',mode+'.o')
s=(q/'focus.c').read_text()
i=s.index('typedef void (*Rgb)');j=s.index('int main(int argc',i)
s=s[:i]+''.join(f'extern void {m}(float*,const int32_t*,float,size_t);\n' for m in modes)+'typedef void (*Convert)(float*,const int32_t*,float,size_t);\nstatic const Convert impl[]={'+','.join(modes)+'};\nstatic const char *labels[]={'+','.join('"'+m+'"' for m in modes)+'};\n'+s[j:]
s=s.replace('k<3;', 'k<4;').replace('%3;','%4;').replace('v=2-v','v=3-v').replace('Rgb fn','Convert fn').replace('fn(g8,rgb8,(int)n)','fn(df,a32,0.5f,n)')
assert 'fn(g8' not in s
# Use the same argument and output as the short.c control for every trip count.
src=(r/'fixtures/short.c').read_text(); match=re.search(r'run_i32_to_f32\(void\)\s*\{([^}]+)\}',src)
args=re.search(r'k_i32_to_f32\(([^)]+)\)',match[1])[1]
s=s.replace('fn(df,a32,0.5f,n)',f'fn({args})')
Path('focus.c').write_text(s)
run('clang','-O2','-I'+str(r/'fixtures'),'-ffunction-sections','-c','focus.c','-o','focus.o')
expected={int(v[1]):v[-1] for line in Path('/tmp/buster-tier-live/distance-results/receipts/short-clang-znver5.tsv').read_text().splitlines() if (v:=line.split())[0]=='i32_to_f32'}
for pad in (0,16,32,48):
 objs=[]
 for m in modes:
  offset=next(int(v[0],16) for line in out('nm','-n',m+'.o').splitlines() if (v:=line.split())[-1]==m)
  n=f'pad-{pad}-{m}';Path(n+'.s').write_text(f'.text\n.p2align 6\n.fill {(pad-offset)%64},1,0x90\n.section .note.GNU-stack,"",@progbits\n')
  run('clang','-c',n+'.s','-o',n+'.o');objs.extend((n+'.o',m+'.o'))
 exe=f'bench-{pad}';run('clang','-no-pie','focus.o',*objs,'-lm','-o',exe)
 addr=[line for line in out('nm','-n',exe).splitlines() if line.split()[-1] in modes]
 assert len(addr)==4 and all(int(line.split()[0],16)%64==pad for line in addr)
 Path(f'receipts/{pad}.address').write_text('\n'.join(addr)+'\n')
 data=out('./'+exe,'verify')
 assert len(data.splitlines())==100 and all(expected[int(v[2])]==v[-1] for line in data.splitlines() if (v:=line.split()))
 Path(f'receipts/{pad}.verify').write_text(data)
