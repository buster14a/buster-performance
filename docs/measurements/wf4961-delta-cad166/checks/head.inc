static void generate_head(FILE* f, unsigned index)
{
    FILE* const h = fopen("prefix.h","wb");
    if (h == NULL)
    {
        exit(12);
    }
    fputs("#define A(x) ((x) + 1)\n", h);
    fclose(h);
    fputs("#include \"prefix.h\"\n", f);
    if(index % 17u == 0) fputs("__attribute__((weak)) int w(void);\n", f);
    if(index % 23u == 0) fputs("extern int v __asm__(\"alias0\"); int read_v(void) {return v;}\n",f);
    if(index % 41u == 0) fputs("extern int some_function(int); static int (*fn)(int) = some_function;\n", f);
    const unsigned mode = index % 8u;
    const unsigned pos = 14848u + r(2048u);
    if(mode==0u || mode==1u)
    {
        fprintf(f,"%schar section[%u] = { 1, 2, 3, 4 };\n",mode ? "const " : "",pos);
        if (index%13u==0u) fputs("__thread char tls[64]={3};\n",f);
    }
    if(mode==2u || mode==3u)
    {
        const unsigned n = 1u+r(204u);
        for(unsigned j=0;j<n;++j)
        {
            if(mode==2u) fprintf(f, "int f%u(int a) { if (a) return a+%u; return %u; }\n",j,j,j+5u);
            else fprintf(f,"int obj_%u = %u;\n",j,j+1000u);
        }
    }
    if(mode==4u)
    {
        fputs("int long_name_", f);
        for (unsigned j=0; j<pos; ++j) fputc('a'+(j%26u),f);
        fputs(" = 7;\n",f);
    }
    if(mode==5u)
    {
        const unsigned n = 135u+r(202u);
        for(unsigned j=0;j<n;++j) fprintf(f,"int long_prefix_0123456789_name%d;\n",j);
    }
    if(mode==6u)
    {
        fputs("extern int ext(int);\nint big(int x) { int value=0;\n",f);
        const unsigned n = 155u+r(870u);
        for(unsigned j=0;j<n;++j) fprintf(f,"value += ext(x+%u);\n",j);
        fputs("return value;}\n",f);
    }
    if(mode==7u)
    {
        fprintf(f,"__attribute__((aligned(%u))) double data = 1.0;\n",1u<<(2u+r(14u)));
        fputs("int f(int *p) { int t = p[3];\n",f);
        const unsigned n = 130u + r(750u);
        for(unsigned j=0;j<n;++j) fprintf(f, "t ^= p[%u] + %u;\n",r(32u),r(100000u));
        fputs("return t; }\n",f);
    }
    fputs("long foo(long a, long b) { return a ? A(b) : (b - 3); }\n", f);
    if(index % 47u == 0) fputs("int wrong(void){return ;}\n", f);
}
