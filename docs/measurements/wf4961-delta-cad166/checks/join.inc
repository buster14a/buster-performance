static void generate_join(FILE* f,unsigned i)
{
    static const char* const rhs[]={"0","1","0u","1LU","3L","017","0x83","0xffffffff","4294967296LL","18446744073709551615ULL","(1+2)","OTHER","(-1)","xyz","(3)","4","5","__COUNTER__","105 + 3","1/0","0 ? 1/0 : 1"};
    static const char* const form[]={"J(a,b) a ## b","J(a,b) a ## b","J(a,b) a ## b","J(a,b) b ## a","J(a,b) a ## Mid ## b","J(a,b) pre ## a ## b ## post","J(a,b) b ## a ## b","J(a,b) a ## a","J(a,b) a ## b || OTHER","J(a,b) (a ## b)","J(a,b) a ## b ## c","J(a,b) pre ## b","J(a,b) b ## post","J(a,b) a ## b ## N","J(a,b) a ## a ## a ## a","J(a,b) Z ## a"};
    static const char* const calls[]={"J(abc,def)","J(abc,def)","J(abc,def)","J(abc,def)","J(abc,def)","J ( abc , \tdef )","J(abc,de)","J(abc,d)","J(abc,def0)","J(abc,macro)","J(abc,0)","J(ab,cdef)","J(_,_)","J(__,LINE__)","J(_x__,abc)","J(__has_,include)","J(abc,DEF)","J(def,abc)","J(__,COUNTER__)","J(abc,def)","J(def,ined)","J(abc,)","J(abc/**/,def)","J(_,_has_feature)","J(abc,a)","J(abc,1e2)","J( abc,def )"};
    const char* const val=rhs[r(sizeof(rhs)/sizeof(*rhs))];
    fprintf(f,"#define OTHER %u\n#define macro 1\n#define abc x\n#define def y\n",r(4));
    const char* const names[]={"abcdef","defabc","abcMiddef","preabcdefpost","defabcdef","abcabc","abcdefc","predef","defpost","abcdefN","abcabcabcabc","Zabc"};
    for(unsigned j=0;j<12;j++)fprintf(f,"#define %s %s\n",names[j],val);
    for(unsigned j=0;j<9;j++)
    {
        fprintf(f,"#undef J\n#define %s\n",form[r(sizeof(form)/sizeof(*form))]);
        fprintf(f,"#if %s%s %s\nint v%u = 1;\n#else\nint v%u=2;\n#endif\n",r(2)?"":"!",calls[r(sizeof(calls)/sizeof(*calls))],r(2)?"":"== 1",j,j);
    }
    if(i%71==0)fputs("#if J(__,COUNTER__)\nint k;\n#endif\n",f);
    fputs("int end=__COUNTER__;\n",f);
}
