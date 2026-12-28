static void bool_expr(FILE* f,unsigned n,unsigned ar,unsigned mode)
{
    static const char* const op[]={"||","&&","|","^","&","==","!=","<","<=",">",">=","<<",">>","+","-","*","/","%"};
    static const char* const atoms[]={"U","X","Y","Z","A","B","0","1","2","63","2147483647","0xffffffff","4294967296LL","18446744073709551615ULL","0x87u","'P'","0x8000000000000000u"};
    const unsigned par=(r(5)<2);
    if(par)fputc('(',f);
    if(n==1u)
    {
        if(mode==12&&r(8)==0)fputc('!',f);
        if(mode==13&&r(8)==0)fputc('-',f);
        if(mode==14&&r(8)==0)fputs("NEXT",f);
        else if(ar&&r(3)==0)fputc('a'+r(ar),f);
        else fputs(atoms[r(mode<6?10:17)],f);
    }
    else
    {
        unsigned cut=1+r(n-1);
        bool_expr(f,cut,ar,mode);
        fprintf(f," %s ",op[r(mode<7?16:18)]);
        bool_expr(f,n-cut,ar,mode);
    }
    if(par)fputc(')',f);
}
static void generate_logic(FILE* f,unsigned i)
{
    static const char*const arg[]={"0","2","0xff","17","2147483648u","0xffffffff","0xFFFFFFFFFFFFFFFFULL","'Z'","63","4294967296ULL","B","(2+X)"};
    fputs("#define X 3\n#define Y 13\n#define Z (15)\n#define A 42\n#define B 17\n#define NEXT X\n",f);
    for(unsigned j=0;j<20;j++)
    {
        unsigned ar=r(6),mode=r(16),n=1+r(9);
        if(r(27)==0){fputs("#undef X\n",f);if(r(2))fprintf(f,"#define X %u\n",r(15));}
        fprintf(f,"#define P%u(",j);
        for(unsigned k=0;k<ar;k++)fprintf(f,"%s%c",k?",":"",'a'+k);
        fprintf(f,") %s",mode!=15?"(":"");
        bool_expr(f,n,ar,mode);
        if(mode!=15)fputc(')',f);
        if(i%40==2&&j==19)fputs(" + )",f);
        fprintf(f,"\n#if %sP%u(",r(2)?"":"!",j);
        for(unsigned k=0;k<ar;k++)fprintf(f,"%s%s",k?",":"",arg[r(mode==15?12:10)]);
        fprintf(f,")%s\nint v%u=1;\n#else\nint v%u=3;\n#endif\n",r(2)?"":" || defined(O)",j,j);
    }
}
