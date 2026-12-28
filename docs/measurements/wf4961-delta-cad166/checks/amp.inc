static void generate_amp(FILE* f, unsigned index)
{
    static const char* const expr[] = {
        "&a", "&((a))", "&*p", "&p", "&s.x", "&(s.x)", "&((s)).x",
        "&(p[i])", "&(p)[i]", "&(((p)[i]))", "&v->y", "&((v)->x)",
        "&((v))->y", "&v", "&i", "(void *)&i", "&i + (i & 1)",
        "&p[!!use(&p)]", "(&(p))[0]", "&(p[use(&a)])",
        "(i & j) ? &i : &j", "&(int){i}", "&a + (j++ & i)",
        "&p[0] + (i-- & j)", "(void*)(long)(i & 0x7ffffffffLL)",
        "(void*)(long)(s.x & i)", "(void*)(long)(p[i] & j)",
        "(void*)(long)(sizeof(int) & j)", "&((p[j]))",
        "(void*)(\"str\" & i)", "&(p+1)", "&(int)i", "&(i++ )",
        "&", "&(((i))", "&p[", "&+(i)", "&missing", "&(struct S){i, j}"
    };
    fputs("extern int use(const void*);\nstruct S{int x,y;};\n"
          "#define TAKE(X) use(X)\n"
          "static inline int z(int q){return TAKE(&q);}\n"
          "int f(int *p, struct S *v, int i,int j){int a=i; struct S s={i,j};\n",f);
    for(unsigned j=0; j<(index&63u);j++) fputc(';',f);
    if((index & 255u)<3u)
    {
        unsigned n=63u+((index>>8u)%5u);
        for(unsigned j=0;j<n;++j) fprintf(f,"int near%u=i+%u;use(&near%u);\n",j,j,j);
    }
    for(unsigned j=0,n=1u+r(6);j<n;++j)
    {
        unsigned k=r(sizeof(expr)/sizeof(expr[0]));
        if((index%4u)!=0u && k>=29u) k%=29u;
        fprintf(f, "i += %s(%s);",r(2)?"TAKE":"use",expr[k]);
        for(unsigned m=0,n=r(70);m<n;++m) fputc(';',f);
    }
    fputs("return z(i)+j+p[0]+s.x+a;}\n",f);
}
