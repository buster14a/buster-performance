static void generate_run(FILE* f, unsigned index)
{
    FILE* h=fopen("probe.h","w");
    if(!h)exit(21);
    const bool guard=index%2==0;
    if(guard) fputs("#ifndef GUARD\n#define GUARD\n",h);
    fprintf(f,"#define ON 1\n#define K %u\n#include \"probe.h\"\n#include \"probe.h\"\nint last = __COUNTER__;\n", index);
    const char* const expressions[] = {
        "defined(A) && !defined(B)", "!defined ON", "defined(Y) || defined(OFF)", "defined(YES)",
        "defined(OFF) || !defined(ON)", "defined(OFF) && defined(ON) || defined(YES)",
        "defined(ON)", "!defined(OFF)", "defined(ON) || __COUNTER__", "__COUNTER__ < 1",
        "0", "1", "(ON)", "defined(\tA)", "defined $Y", "defined(OFF) && NOT(1)",
        "defined(A) && defined(B) || defined(C) && defined(D)", "defined(ON) && !defined(YES)",
        "defined(A) && !defined(B) && !defined(C) && !defined(D) && !defined(E)",
        "defined(ON) && !defined(B) && !defined(C) && !defined(D)", "defined()","_Pragma(\"\")"
    };
    for(unsigned j=0;j<20;j++)
    {
        const unsigned k=r((index&7)==0?22:(j==10?20:6));
        fprintf(h,"#if %s\n",expressions[k]);
        if(r(2)) fprintf(h,"%*s\n", (int)r(141),"");
        if (j==11 && (index%8==1)) fputs("#/**/if 1\n#endif\n",h);
        if (j==8 && (index%5==1)) fputs("/*\n#endif\n*/\n",h);
        if (j==7 && (index%4==0)) fputs("#else\n",h);
        if (j==6 && (index%7==3)) fputs("#elif __COUNTER__\n",h);
        fprintf(h,"#define TERM%u %u\n#endif\n",j,j+1);
        if(r(4)==0) fputs("\n",h);
    }
    if(guard) fputs("#endif\n",h);
    if(fclose(h))exit(22);
    for(unsigned j=0;j<20;j++)fprintf(f,"#ifdef TERM%u\nint e%u = TERM%u;\n#endif\n",j,j,j);
}
