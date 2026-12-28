static void generate_wake(FILE* f, unsigned index)
{
    static const char* const args[] = {
        "i", "v[(i,2)]", "q(i,i+1)", "(i++, i-1)", "i+0",
        "((struct S){i, 1}).x", "(int[]){i, 4, 8}[1]",
        "(int)(long)\"x\"", "z", "(i?i:3)", "(i?q(i,1):v[i&1])",
        "(sizeof(struct S) + sizeof(int[2]))", "Q(1,2)", "(int)1.25", "i%7",
        "({int k=i; k+1;})", "((i))", "(int)(i&3)", "(i*8)", "2",
        "f(f(1,i),2)", "q(q(1,i),i)", "__builtin_choose_expr(1, i, 0)",
        "(_Generic((i),int:q,default:q))(1,2)", "((i,1),2)"
    };
    static const unsigned edge[] = {0,1,2,3,7,8,15,16,17,31,32,33,48,62,63,64,65,66,79,128};
    const unsigned n=index%4u ? 1u+r(18) : edge[(index/4u)%(sizeof(edge)/sizeof(edge[0]))];
    const unsigned mode=(index/9u)%7u;
    fputs("#define Q(a,b) q((a),(b))\n"
          "struct S {int x,y;};\nextern int f(int,...);\n"
          "extern int q(int,int);\nextern _Noreturn void vanish(int);\n"
          "static inline __attribute__((always_inline)) int g(int a,int b){return q(a,b);}\n"
          "extern int (*fp)(int,...);\n"
          "int test(int i, int *v){int z=g(i,3);",f);
    for(unsigned j=0, p=r(76);j<p;++j) fputc(';',f);
    if(index%11u==0) fputs("if(i<0){vanish(z);z=i;}",f);
    if(index%31u==0) fputs("int a=1,b=q(i,2),c=(i,3);z+=a+b+c;",f);
    if(index%29u==0) fputs("for(int a=q(i,3),b=i;a<b;++a){z+=a;} ",f);
    fputs(mode==1 ? "return fp(" : mode==2 ? "return (*fp)(" : mode==3 ? "return q(" : "return f(",f);
    for(unsigned a=0;a<n;++a)
    {
        if(a) fputc(',',f);
        if(mode==4 || mode==5) fputc((int)('1'+r(8)),f);
        else if(a==1 && index%5u==0)
        {
            const unsigned depth=1u+r(index%13u ? 76u:260u);
            for(unsigned k=0;k<depth;++k) fputc('(',f);
            fputc('i',f);
            for(unsigned k=0;k<depth;++k) fputc(')',f);
        }
        else if(a==3 && index%17u==0) fputs("i[i,0]",f);
        else if(a==2 && index%13u==0) fputs("\"argument\"",f);
        else fputs(args[r(sizeof(args)/sizeof(args[0]))],f);
    }
    const char* suffix = index%23u==0u ? ",);" : index%41u==0u ? "));" :
                         index%43u==0u ? "];" : index%59u==0u ? ",,4);" : ");";
    fprintf(f,"%s}\n",suffix);
}
