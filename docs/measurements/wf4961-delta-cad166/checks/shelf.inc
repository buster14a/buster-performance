static void generate_shelf(FILE* f, unsigned index)
{
    static const unsigned edge[] = {
        0,1,2,14,15,16,17,20,21,22,23,30,31,32,33,40,41,42,43,62,63,64,65,84,85,86,87,98,99,
        100,101,102,103,104,105,106,107,108,109,110,111,126,127,128,129,160,169,170,171,210,257
    };
    const unsigned n=edge[index%(sizeof(edge)/sizeof(edge[0]))], d=1+r(4);
    const unsigned m=r(112);
    const unsigned bad=(index/37u)%9u;
    fputs("#define INLINE static inline __attribute__((always_inline))\n"
          "typedef int (*action)(int);\nstruct A { int v;",f);
    for(unsigned a=0;a<n;++a) fprintf(f, "int f%u;",a);
    fputs("};\nstruct B {struct A a; action go;};\n",f);
    fputs("extern int vla(int n, int p[n]);\nextern int xcall(",f);
    for(unsigned a=0;a<m;++a) fprintf(f, "int a%u,",a);
    fputs("struct B *b);\n",f);
    for(unsigned i=0;i<d;++i)
    {
        fprintf(f, "INLINE int g%u(struct B *b, int i){",i);
        const unsigned p=(index+i)%3u==0 ? n*3u : r(100);
        for(unsigned j=0;j<p;++j) fputc(';',f);
        if (i==0 && n!=0) fprintf(f,"i+=b->a.f%u;",bad==1?n:r(n));
        if (i==0 && bad==0) fputs("i+=b->a.missing;",f);
        if (i==0 && (index%3u)==1u) fputs("i+=b->go(i);",f);
        if (i==0)
        {
            fputs("return xcall(",f);
            for(unsigned a=0;a<m;++a) fputs("i,",f);
            fputs("b)+i;}\n",f);
        }
        else fprintf(f,"return i + g%u(b,i);}\n",i-1);
    }
    fprintf(f, "int h(struct B *b, int i) {int p[4]={1}; return g%u(b,i)+vla(4,p)+b->a.v;}\n",d-1);
    if (bad==2) fputs("struct C {struct B b; int x; int x;};int c(struct C *p){return p->x;}\n",f);
}
