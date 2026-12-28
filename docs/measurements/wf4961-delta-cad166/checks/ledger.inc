static void generate_ledger(FILE *f, unsigned index)
{
    FILE *h=fopen("probe.h","w");
    if (!h) exit(32);
    unsigned n=9+r(100);
    if (index%83u==0u) n=4200+r(8500);
    const unsigned offset=1+r(400000);
    const bool header=index%3!=0;
    FILE *out=header?h:f;
    unsigned shape=index%9;
    fputs("#define A_NOW 3\n#define EXPAND_(a) a\n#define EXPAND(a) EXPAND_(a)\n#define CAT_(a,b) a##b\n#define CAT(a,b) CAT_(a,b)\n",out);
    const char* const rep[]={"__LINE__", "__COUNTER__", "__FILE__", "FUTURE_003", "0029", "0x46UL", "5u", "A_NOW","__has_include","4e1","1.5","'k'","A_NOW/*x*/","A_NOW /*xx*/","", "44 + A_NOW", "(int)1","33\\\n4", "A_NOW ## A_NOW", "1999999999", "$FOO", "__LInE__","A_N\\\nOW","4\\\r\n44","0L","035UL", "0x08","12u","4567U","__LINE__//comment","_Float128"};
    for (unsigned i=0;i<n;++i)
    {
        unsigned j=offset+i;
        const char* prefix = i%2 ? "S" : "LONGNAME_";
        if (shape==1) prefix="Q";
        if (shape==2) prefix="MEDIUM_ID_";
        if (shape>4 && !r(20)) fputc('\n',out);
        fprintf(out,"%s%s%u", (shape>3&&!r(15))?"# \tdefine\t":"#define ", prefix,j);
        const char* gap=(shape>3&&!r(10))?" \t":" ";
        if(shape==0 || (shape!=2 && r(9)<6))
        {
            unsigned k=1+r(8);
            unsigned v=0;
            for(unsigned p=0;p<k;++p) v=10*v+r(10);
            fprintf(out,"%s%u",gap,v);
        }
        else if(r(14)!=0) fprintf(out,"%s%s",gap,rep[r(sizeof(rep)/sizeof(*rep))]);
        fprintf(out,"%s\n",(shape>4 && !r(17))?"\r":"");
    }
    fclose(h);
    if (header) fputs("#include \"probe.h\"\n",f);
    fputs("#define FUTURE_003 7\n",f);
    unsigned visits=1+r(50);
    for(unsigned t=0;t<visits;++t)
    {
        unsigned i=r(n);
        unsigned j=offset+i;
        const char *prefix=i%2?"S":"LONGNAME_";
        if (shape==1) prefix="Q";
        if (shape==2) prefix="MEDIUM_ID_";
        char key[50];
        snprintf(key,sizeof key,"%s%u",prefix,j);
        switch (r(9))
        {
        case 0: fprintf(f,"#ifdef %s\nint v%u = 8;\n#endif\n",key,t); break;
        case 1: fprintf(f,"#undef %s\n#define %s 19\nint v%u = %s;\n",key,key,t,key);break;
        case 2: fprintf(f,"int v%u = CAT(%s,%u);\n",t,prefix,j);break;
        case 3: fprintf(f,"#if %s < 5000\nint v%u = 1;\n#endif\n",key,t);break;
        case 4: fprintf(f,"#define %s(x) x+1\nint v%u = %s(3);\n",key,t,key);break;
        case 5: fprintf(f,"#pragma push_macro(\"%s\")\n#undef %s\n#define %s 7\n#pragma pop_macro(\"%s\")\nint v%u = %s;\n",key,key,key,key,t,key);break;
        case 6: fprintf(f,"#if defined(%s)\nint v%u = EXPAND(%s);\n#endif\n",key,t,key);break;
        case 7: fprintf(f,"#undef %s\nint %s;\n",key,key);break;
        default:fprintf(f,"int v%u = %s;\n",t,key);break;
        }
    }
    fputs("int end = __COUNTER__;\n",f);
}
