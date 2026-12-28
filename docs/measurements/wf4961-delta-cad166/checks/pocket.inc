static void generate_pocket(FILE* f, unsigned index)
{
    FILE *h=fopen("num-prefix.h","w");
    if(!h) exit(9);
    fputs("#define CAT_(a,b) a##b\n#define CAT(a,b) CAT_(a,b)\n#define STR_(a) #a\n#define STR(a) STR_(a)\n",h);
    fputs("#define VAL 0xfedcba9876543210ULL\n#define FL 0x1.fffffffep9L\n",h);
    for(unsigned i=0u;i<index%9u;++i)
    {
        fprintf(h,"#define X%u %u.4L\n#define Y%u 0x%08x123LL\n",i,i,i,i+4u);
    }
    fclose(h);
    fputs("#include \"num-prefix.h\"\n",f);
    fputs("const char *s0[]={STR(VAL),STR(FL),STR(__LINE__),STR(CAT(0x2abcde012, ULL))};\n",f);
    const unsigned both=index%2u;
    for (unsigned j=0u; j<2u; ++j)
    {
        unsigned n=60u+r(39u);
        if(index%13u==0u)n=r(244u)+1u;
        if(j^both)
        {
            fputs("long double a[]={\n",f);
            for(unsigned k=0u;k<n;++k)
            {
                switch(r(7u))
                {
                    case 0u:fputs("FL,",f);break;
                    case 1u:fprintf(f,"0x1.%xp+%uL,",r(10000000),r(222));break;
                    case 2u:fprintf(f,"CAT(1.23,e%u),",r(20));break;
                    case 3u:fprintf(f,"%u.23f,",r(10000u));break;
                    default:fprintf(f,"-1.%08uL,",r(100000000));break;
                }
            }
        }
        else
        {
            fputs("unsigned long long b[]={\n",f);
            for(unsigned k=0u;k<n;++k)
            {
                switch(r(7u))
                {
                    case 0u:fputs("VAL,",f);break;
                    case 1u:fprintf(f,"0x%08x123ULL,",r(2147483647));break;
                    case 2u:fprintf(f,"CAT(0x%u,4338473L),",r(150));break;
                    case 3u:fprintf(f,"CAT(0x%08x828,ULL),",r(2147483647));break;
                    default:fprintf(f,"1%010uLL,",r(100000000));break;
                }
            }
        }
        fputs("};\n",f);
    }
    fputs("long double g(int n) {return a[n]+FL+(long double)(b[n]^VAL);}\n",f);
    fputs("const char *s[]={STR(VAL),STR(FL),STR(CAT(34.5000,e12)), STR(0x1234ABC5678ULL)};\n",f);
    if(index%19u==0u)fputs("int z=0.1.55f;\n",f);
}
