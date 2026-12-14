from random import Random
from pathlib import Path
rnd=Random(40161)
with open("edge.c","w") as f, open("edge_main.c","w") as m:
    f.write('#define STEP(n) ((n)+3)\n')
    m.write('#include <stdio.h>\n')
    arrays=[]
    for i in range(64):
        f.write('#if 0\n'+' '*i+'/*/\n#endif\n*/\n#if 0\n"/*" // ignored\n#endif\n#else\n')
        f.write('unsigned int a%d[] = {\n'%i+' '*i)
        n=200+i
        for j in range(n):
            num=rnd.randrange(256)
            f.write(('0x%02x' if i%2==0 else '0X%02X')%num+','+rnd.choice(['','','',' ','  ','\r\n','\t']))
        f.write(rnd.choice(['12u','077','259','0xaa + 9','STEP(4)','0xff','0x3f /* q */','0xFF ,'])+'};\n#endif\n')
        m.write('extern unsigned int a%d[];\n'%i)
        arrays.append(('a'+str(i),n+1))
        f.write('unsigned int b%d[] = {\n'%i)
        for j in range(n):
            num = rnd.randrange(10**rnd.randint(1,5))
            v = rnd.choice(['0%o'%num,'%du'%num,'%d'%num,'0x%X'%num]) if j%139 == 0 else str(num)
            f.write(v + ','+rnd.choice(['','','',' ','\t','\n']))
        f.write('};\n')
        m.write('extern unsigned int b%d[];\n'%i)
        arrays.append(('b'+str(i),n))
    m.write('int main(void){\n')
    for nam, length in arrays:
        m.write('fwrite(%s, sizeof(unsigned int), %d, stdout);\n'%(nam,length))
    m.write('return 0; }\n')
with open('hex.c','w') as f:
    for i in range(128):
        f.write('const unsigned char a%d[] = {\n'%i)
        for k in range(4096):
            f.write(''.join('0x%02x,'%((i+j+k)&255) for j in range(16))+'\n')
        f.write('};\n')
