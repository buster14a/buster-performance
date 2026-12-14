from pathlib import Path
import sys
out=Path(sys.argv[1])
lines=['struct kernel { unsigned width; int displacement; void (*apply)(unsigned char*, const unsigned char*, const unsigned char*); };']
records=[]
for width in [16,32,64]:
    t=f'V{width}'
    lines.append(f'typedef unsigned long long {t} __attribute__((vector_size({width}), aligned(1), may_alias));')
    offsets=sorted(set([0,1,-1,15,-15,16,-16,63,-64,64,65,-65,126,127,128,129,-127,-128,-129,
                        32*127,32*128,-32*128,-32*129,64*126,64*127,64*127+1,64*128,-64*127,-64*128,-64*128-1,-64*129,12003,-12003]))
    for i,disp in enumerate(offsets):
        name=f'k_{width}_{i}'
        lines.append(f'static void {name}(unsigned char *out,const unsigned char *base,const unsigned char *mask) {{ *({t}*)out = *(const {t}*)(base+({disp})) ^ *(const {t}*)mask; }}')
        records.append(f'{{ {width},{disp},{name} }}')
    lines.append(f'{t} wide{width}({t} a,{t} b,{t} c,{t} d,{t} e,{t} f,{t} g,{t} h) {{ return ((a^b)+(c^d))^((e^f)+(g^h)); }}')
lines+=['const struct kernel kernels[]={'+','.join(records)+'};',f'const unsigned count={len(records)};']
out.write_text('\n'.join(lines)+'\n')
