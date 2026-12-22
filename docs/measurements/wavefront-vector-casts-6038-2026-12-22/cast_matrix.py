# casts between every vector and scalar of one size, by the place of the operand and the use of the result
vecs={4:[('vs2','short',2),('vc4','char',4),('vi1','int',1),('vf1','float',1),('vuc4','unsigned char',4)],
8:[('vi2','int',2),('vs4','short',4),('vc8','signed char',8),('vf2','float',2),('vl1','long long',1),('vd1','double',1),('vu2','unsigned',2)],
16:[('vi4','int',4),('vl2','long long',2),('vd2','double',2),('vf4','float',4),('vc16','char',16),('vq1','__int128',1)],
2:[('vc2','char',2),('vs1','short',1)],1:[('vc1','char',1)]}
scal={1:['char','unsigned char'],2:['short','unsigned short'],4:['int','unsigned'],8:['long','unsigned long long'],16:['__int128','unsigned __int128']}
import sys
print('int printf(const char*, ...); void* memcpy(void*,const void*,unsigned long);')
print('typedef unsigned char u8; static void show(int id,const void*p,int n){printf("%d:",id);for(int i=0;i<n;i++)printf("%02x",((const u8*)p)[i]);printf("\\n");}')
for sz,l in vecs.items():
    for n,e,c in l: print(f'typedef {e} {n} __attribute__((vector_size({sz})));')
print('static const u8 raw[16]={0x81,0x92,0xa3,0x34,0xc5,0x56,0xe7,0x18,0x99,0x2a,0xbb,0x4c,0xdd,0x6e,0x7f,0x90};')
id=0;calls=[]
def fn(body):
    global id
    id+=1; calls.append(id)
    print(f'static void t{id}(void){{'+body.replace('@ID',str(id))+'}')
for sz in vecs:
  for n,e,c in vecs[sz]:
    init='{'+','.join(f'({e})raw[{i}]' for i in range(c))+'}'
    for s in scal[sz]:
      # vector to scalar
      pre=f'{n} v; memcpy(&v,raw,{sz});'
      fn(pre+f'{s} x=({s})v; show(@ID,&x,{sz});')
      fn(pre+f'{n}*p=&v; {s} x; x=({s})*p; show(@ID,&x,{sz});')
      fn(pre+f'{s} x=({s})(v^v|v); show(@ID,&x,{sz});') if e not in('float','double') else fn(pre+f'{s} x=({s})(v); show(@ID,&x,{sz});')
      fn(pre+f'{n} a[2]={{v,v}}; int i=1; {s} x=({s})a[i]+({s})1; show(@ID,&x,{sz});')
      fn(pre+f'long long x=(long long)({s})v; show(@ID,&x,8);')
      fn(pre+f'int x=({s})v?3:4; int y=!({s})v; int z=({s})v==({s})5; show(@ID,&x,4);show(@ID,&y,4);show(@ID,&z,4);')
      # scalar to vector
      pre=f'{s} x; memcpy(&x,raw,{sz});'
      fn(pre+f'{n} v=({n})x; show(@ID,&v,{sz});')
      fn(pre+f'{s}*p=&x; {n} v; v=({n})*p; show(@ID,&v,{sz});')
      fn(pre+f'{n} v=({n})({s})(x+({s})1); show(@ID,&v,{sz});')
      fn(pre+f'{n} v=({n})({s})(x+({s})1)+({n})x; show(@ID,&v,{sz});')
      fn(pre+f'{e} v=(({n})x)[{c-1}]; show(@ID,&v,sizeof v);')
      fn(pre+f'int i={c-1}; {e} v=(({n})x)[i]; show(@ID,&v,sizeof v);')
      fn(f'{n} v=({n})({s})0x1234567; show(@ID,&v,{sz});')
      fn(f'{n} v=({n})({s})-3; show(@ID,&v,{sz});')
      fn(f'static struct {{char c; {n} v;}} g; {pre} g.v=({n})x; show(@ID,&g.v,{sz}); show(@ID,&g,{sz});')
      fn(pre+f'{s} y=({s})({n})x; show(@ID,&y,{sz});')
      fn(pre+f'{n} a[2]={{({n})x,({n})x}}; show(@ID,a,2*{sz});')
      fn(pre+f'int k=raw[0]; {n} v=k?({n})x:({n})({s})0; show(@ID,&v,{sz});')
      print(f'static {n} __attribute__((noinline)) r{id}({s} x){{return ({n})x;}}\nstatic {s} __attribute__((noinline)) q{id}({n} x){{return ({s})x;}}')
      k=id
      fn(pre+f'{n} v=r{k}(x); show(@ID,&v,{sz}); {s} y=q{k}(v); show(@ID,&y,{sz}); v=r{k}(({s})v); show(@ID,&v,{sz}); y=q{k}(({n})y); show(@ID,&y,{sz});')
    for n2,e2,c2 in vecs[sz]:
      fn(f'{n} v; memcpy(&v,raw,{sz}); {n2} w=({n2})v; show(@ID,&w,{sz});')
print('int fork(void);int wait(int*);void _exit(int);int fflush(void*);static void go(void(*f)(void)){fflush(0);if(!fork()){f();fflush(0);_exit(0);}wait(0);}')
print('int main(void){'+''.join(f'go(t{i});' for i in calls)+'return 0;}')
