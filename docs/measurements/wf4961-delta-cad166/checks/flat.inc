static void generate_flat(FILE *f, unsigned i)
{
    unsigned n = 1+r(32);
    unsigned bits = (r(2)?64:128);
    unsigned old = bits;
    fputs("enum { A = 5, B = 2, C = -42, D = 2147483647 };\n", f);
    fputs(r(5)?"struct __attribute__((packed)) V { ":"struct V { ",f);
    const char* ty[] = { "unsigned long", "unsigned", "unsigned char", "signed long" };
    const unsigned max[] = {64,32,8,64};
    unsigned k = r(4);
    for(unsigned j=0;j<n;j++)
    {
        unsigned left=bits-(n-j-1);
        if(left>max[k])left=max[k];
        unsigned b = (j==n-1 && i%4==0) ? left : 1 + r(left/((n-j)>4?(n-j)/2:1) + 1);
        if(b>left)b=left;
        fprintf(f, "%s m%u:%u; ",ty[k],j,b);
        bits-=b;
    }
    fprintf(f,"};\n/* %u bits */\n",old-bits);
    if(i%2) fputs("struct V values[] = {\n",f);
    else fputs("struct V values[16] = {\n",f);
    const char* x[] = { "A","B","C","D","0","2","32","0x7fffffff","0x100000008","0x100000000","0xffffffffffffffffULL","0xDEADBEEFu" };
    const char* z[] = { "bad", "B | C", "-A", "B+C-1", "3.5", "1.25f", "'\\n'", "sizeof(0)", "2147483648", "", "2U" };
    const unsigned opt=i%6;
    unsigned nr=2+r(14);
    unsigned change=1+r(nr-1);
    for(unsigned j=0;j<nr;j++){
        fputs("{",f);
        unsigned len= opt==4 && j==change?r(n):n;
        for(unsigned t=0;t<len;t++){
            if(t)fputc(',',f);
            if(opt==5 && j==change && !t)fprintf(f,".m%u=",r(n));
            if(j==change && t==n/2 && i%3==0)fputs(z[r(11)],f);
            else fputs(x[r(12)],f);
            if(opt==1 || (opt==2 && j>=change) || (opt==3 && j==change)){
                for(unsigned more=r(opt==3?6:3);more;--more)fprintf(f," | %s",x[r(12)]);
            }
        }
        fputs("},\n",f);
    }
    fputs("};\n",f);
}
