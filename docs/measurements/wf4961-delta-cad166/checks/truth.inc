static void generate_truth(FILE* f, unsigned index)
{
    static const char* const args[] = {
        "0","1","-3","!1","!0","x","y++","g(x)","x>y","(x!=0)","0u","1ULL","(int)u","*(p+1)","v","(p?x:y)",
        "(g(1),0)","sizeof(x)","({ int t=y; t+x; })","(int)(long)(x+1)","(long)(int)p[0]","!!p"
    };
    static const char* const ops[] = {" && "," || "," & "," == "," != "," ^ "," && "," || "," && "," || "};
    static const char* const nots[] = {"","","","!","!!","(int)","(unsigned long)","(unsigned char)","(int)(short)"};
    fputs("extern int g(int); extern volatile int v;\nint run(int x,int y,unsigned u,int*p) {\n",f);
    const unsigned n = 1u+r(6u);
    for(unsigned i=0u;i<n;++i)
    {
        const unsigned mode = index%7u;
        const unsigned size = index%41u == 0 ? 1u+r(100u) : 1u+r(10u);
        if(mode<2u) fputs("if (", f);
        else if(mode<4u) fputs("x ^= ", f);
        else if(mode<6u) fputs("y += g(", f);
        else fputs("(void)(", f);
        const unsigned prefix = r(6u);
        const unsigned suffix = r(6u);
        unsigned opened = 0u;
        for(unsigned j=0u;j<size;++j)
        {
            if (j>0u) fputs(ops[r(10u)],f);
            if (j<prefix && r(2u))
            {
                fprintf(f,"%s(",nots[r(9u)]);
                opened++;
            }
            fputs(args[r(22u)],f);
            switch(r(9u))
            {
                case 0: fprintf(f," ? %s : %s",args[r(22u)],args[r(22u)]); break;
                case 1: fprintf(f," ? : %s",args[r(22u)]);break;
                case 2: fprintf(f," && (0 || %s)",args[r(22u)]);break;
                case 3: fprintf(f," || (1 && %s)",args[r(22u)]);break;
                default:break;
            }
            if(j>=suffix && opened && r(2u))
            {
                fputc(')',f);opened--;
            }
        }
        while(opened) {fputc(')', f);opened--;}
        if(index%17u==0 && !i) fputs(" && unknown",f);
        if(index%19u==0 && !i) fputs(" ? 0",f);
        if(mode<2u) fputs(") { ++x; } else { --y; }\n", f);
        else if(mode<4u) fputs(";\n", f);
        else fputs(");\n", f);
    }
    fputs("return x+y;}\n",f);
}
