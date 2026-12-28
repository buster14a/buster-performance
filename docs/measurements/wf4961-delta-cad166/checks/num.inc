static void generate_num(FILE* f, unsigned index)
{
    static const char* const rare[] = {
        "0x1e+1", "0x7E-2", "0x1e -1", "0xBEEP", "0x", "0x1P+2", "0x1.2p0", "0x100000000",
        "0x7fffffff", "0x80000000", "0xffffffff", "0xFFFFFFFFFFFFFFFF", "0x10000000000000000",
        "0x0340000000000001234", "0x12345678UL", "0X4L", "0xul", "0xk", "0x3B+i", "0x3f-1",
        "0x00e+foo", "0X00E+1.2", "1e-0x7", "0.12e-0x7", "1e+0x1p-1", "14e-0x7", "123e+0x2BAD",
        "77777", "0b01010", "0b20", "017777", "00", "018", "0.0", "0X9G", "0x7_","0x2...0",
        "0x12\\\n34", "0x12/**/+1", "0x8YY", "0xFFLL", "0x188i", "0xF5+1", "0xE +1", "0x0",
        "0x11a\\u0123", "0x1e-1e+4", "1.100E-99", "0128e+0", "0x0.0p+2", "0x05uLL",
    };
    fputs("#define STR(x) #x\n#define ID(x) (x)\n#define PASTE(a,b) a##b\n#define FIRST(a,b) (a)\n#define IGNORE(...) 0\n", f);
    fprintf(f, "%*s", (int)(index%128), "");
    const unsigned n = 1u+r(66);
    const unsigned distract = r(n);
    const unsigned mode = index % 8;
    if (mode == 3) fputs("const char *v[]={",f);
    else fputs("double v[]={",f);
    for (unsigned j=0;j<n;++j)
    {
        if (j) fputs(", ",f);
        char num[64];
        if ((mode<6 && distract==j) || (mode==4 && !r(9)))
        {
            strcpy(num,rare[r(sizeof(rare)/sizeof(rare[0]))]);
        }
        else if (mode==5)
        {
            sprintf(num,"%u",r(10000000));
        }
        else
        {
            const unsigned len = (mode==7) ? 2 : 1+r(9);
            num[0]='0'; num[1]=r(2)?'x':'X';
            for (unsigned m=0;m<len;++m) num[2+m]="0123456789ABCDEFabcdef"[r(22)];
            num[2+len]=0;
        }
        switch(mode)
        {
        case 0: fprintf(f,"ID(%s)",num); break;
        case 1: fprintf(f,"IGNORE(%s)",num); break;
        case 2: fprintf(f,"PASTE(%s,U)",num); break;
        case 3: fprintf(f,"STR(%s)",num); break;
        case 4: fprintf(f,"FIRST(37,%s)",num); break;
        default: fputs(num,f); break;
        }
    }
    fputs("};\n", f);
}
