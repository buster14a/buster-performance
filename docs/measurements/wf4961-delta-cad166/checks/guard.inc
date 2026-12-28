static void generate_guard(FILE* f, unsigned index)
{
    char expr[1024]={0};
    unsigned q=0;
    bool prod=true, sum=false;
    const unsigned terms=1u+r(6);
    for(unsigned j=0;j<terms;++j)
    {
        const unsigned exists=r(2), neg=r(2), paren=r(2);
        const unsigned length=1+r((index%5)?30:82);
        if(j)
        {
            const unsigned use_or=r(2);
            if(use_or) { sum|=prod;prod=true; }
            q+=sprintf(expr+q,"%s%s%s",r(2)?" ":"",use_or?"||":"&&",r(2)?"":" ");
        }
        char name[96];
        for(unsigned b=0;b<length;++b) name[b]="Nt$hi_X20"[(b%8)];
        name[length]=0;
        name[0]=(char)('A'+j);
        if(exists) fprintf(f,"#define %s %u\n",name,r(100));
        q+=sprintf(expr+q,"%sdefined%s%s%s",neg?"!":"",paren?"(":" ",name,paren?")":"");
        prod&=neg!=exists;
    }
    const char* const tails[]={"","&&"," &&!"," || +"," && !defined(2)","&&defined $$"," &&defined(abc)"," || __COUNTER__"," + 1", " && Y", " && /", " && (1 ||)", " || defined(zx", " && 0xe+1", "/**/"," || defined (BAD)", "\r", "\t"};
    const char* const traps[]={"#define T 1\n","#undef T\n","#define T(x) #x\n","#if 0\n#elif\n#endif\n","#if 1\n#el\\\nse\n#endif\n","/*\n#endif\n*/\n","//\\\n#endif\n","#if 1\n#else\n#else\n#endif\n","%: if 1\n%:endif\n","%:elif 1\nint x;\n","\t%\\\n:if 0\n#endif\n"," xx\\\t \r\n#endif\n","# define T 0\n","//test\n","x/u/dir\n","#if 1\n","//\\  \n#endif\n","/*","/*\\\n*/\n","\v# if 1\n%:endif\n","'#'\n"};
    fprintf(f,"int a=__COUNTER__;\n%*s#if %s%s\n",index%128,"",expr,index%4==0? tails[r(sizeof(tails)/sizeof(tails[0]))]:"");
    if (index%4==2)
    {
        fprintf(f,"%s\n#else\n%s\n", (sum|prod)?"int x;":"#error filtered",(sum|prod)?"#error missed":"int y;");
    }
    else
    {
        const unsigned prefix=r(145);
        fprintf(f,"%*s\n%s",prefix,"",traps[r(sizeof(traps)/sizeof(traps[0]))]);
    }
    fputs("#endif\nint z=__COUNTER__;\n",f);
}
