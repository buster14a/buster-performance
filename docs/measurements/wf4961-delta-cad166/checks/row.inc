static void generate_row(FILE *f, unsigned i)
{
    fputs("enum { A = 5, B = 2, C = -42, D = 2147483647 };\n"
          "typedef unsigned char u8; typedef unsigned short u16;\n", f);
    fputs("struct S { u8 c; u8 p:3; _Bool b:1; };\n"
          "union U { struct S sub; u16 raw; };\n",f);
    const char* attrs[] = { "", " __attribute__((packed))" };
    const char* data[] = { "u8", "u16", "unsigned", "unsigned long" };
    unsigned size = r(4);
    unsigned n = 1+r(4);
    const char *bits[] = { "u8 a:4, b:2;", "u8 a:1; _Bool b:1;", "u8 a; u8 b;", "u16 a:7; u8 b:2;" };
    const unsigned mode = i%4;
    int nest = r(2);
    fprintf(f,"struct%s V { %s %s m[%u]; %s v; u8 z:5; };\n",attrs[r(2)],bits[mode],data[size],n,nest ? "union U" : "struct S");
    unsigned rows = 4+r(26);
    if (r(2)) fputs("struct V a[] = {\n",f);
    else fprintf(f,"struct V a[%u] = {\n", rows+3);
    const char* x[] = { "A","B","C","D" };
    const char* y[] = { "2", "0", "6", "0xABCDEF", "'b'", "250", "0x100000008", "0x100000000", "0xffffffffffffffffULL" };
    const char* z[] = { "bad", "B | C", "-A", "B+C-1", "3.5", "1.25f", "'\\n'", "sizeof(0)", "2147483648", "", "2U" };
    int variant = r(10);
    int order = r(3);
    int change = 1+r(rows-1);
    int alt = r(10);
    unsigned k = r(9);
    for(unsigned j=0;j<rows;j++)
    {
        if(j)fputs(",\n",f);
        if(variant==5 && j==change)fprintf(f,"[%u] = ",r(j));
        fprintf(f,"{%s,%s,{",variant==2&&j==change? z[r(11)]:x[r(4)],y[k]);
        for(unsigned t=0;t<n;t++)
        {
            if(t) fputc(',',f);
            if(variant==1 && t==n-1 && j==change) break;
            if(variant==3 && j==change && !t) fputs(z[r(11)],f);
            else if(t%2) fputs(x[r(4)],f);
            else fprintf(f,"%u",r(65536));
        }
        fputs("}, {",f);
        if(nest && variant==4 && j==change)fputs(".raw=A",f);
        else
        {
            if(nest)fputs(".sub={",f);
            unsigned idx = order;
            if(j==change && variant==6)idx=(idx+1)%3;
            const char *ids[3] = { "b","p","c" };
            if(alt<4) fprintf(f,".%s=%s, .%s=%s",ids[idx],x[r(4)],ids[(idx+1)%3],y[k]);
            else if(alt<7)fprintf(f,"%s,%s,%s", x[r(4)],y[k],x[r(4)]);
            else if(alt==7)fprintf(f,".c=B,.c=%s",x[r(4)]);
            else if(alt==8)fprintf(f,".p=%s",j==change?"C":"A");
            if(nest)fputc('}',f);
        }
        fprintf(f,"},%s}",variant==7&&j==change?z[r(11)]:x[r(4)]);
    }
    fputs("};\n",f);
}
