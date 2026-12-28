static void generate_args(FILE* f, unsigned index)
{
    static const char* const itypes[] = {"int","unsigned","long","unsigned long","int","long long","unsigned long long","char","unsigned short","_Bool"};
    static const char* const ints[] = {"x","y","z","a","b","u","s","i","j","0","1","42","'a'","X","h(x)","x+1","h(h(z))","p[1]","(x?x:y)"};
    static const char* const ptrs[] = {"p","q","\"str\"","0","p+1","pick(q,x)","(const char*)0"};
    const unsigned n = 1u + (index % 10u < 7u ? r(6u) : 6u + r(5u));
    const unsigned ptr = r(1024);
    const unsigned wide = r(1024);
    fputs("#define X 0x7fff\nextern int h(int);\nextern const char* pick(const char*,int);\n", f);
    fprintf(f, "extern %s callee(", index % 17u == 0 ? "short" : "long");
    for(unsigned a=0;a<n;a++)
    {
        if(a) fputc(',',f);
        const char* t = ptr & (1u<<a) ? "const char*" : (wide & (1u<<a)) ? "long" : itypes[r(index%8u==0 ? 10u : 7u)];
        fputs(t, f);
    }
    if(index % 23u == 0) fputs(",...",f);
    fputs(");\nlong body(int x,unsigned y,long z,const char *p,const char* q) {"
          "signed char a=(signed char)y; unsigned char b=(unsigned char)x;"
          "unsigned short u=(unsigned short)z;short s=(short)y;int i=x+1; long j=z-2;", f);
    if (index % 37u == 0) fputs("int *v=&x; *v=i;",f);
    if (index % 19u == 0) fputs("const char * volatile w=p; p=w;",f);
    unsigned count = index % 97u == 0 ? 12u + r(40u) : 1u + r(4u);
    fputs("long t=0;",f);
    for(unsigned c=0;c<count;c++)
    {
        fputs(c & 1u ? "t-=callee(" : "t+=callee(",f);
        const unsigned given = (index%13u==0 && c==0) ? (index%2u?n-1u:n+1u) : n;
        for(unsigned a=0;a<given;a++)
        {
            if(a) fputc(',',f);
            if(ptr & (1u<<a)) fputs(ptrs[r(index%3u ? 4u : 7u)],f);
            else fputs(ints[r(index%3u ? 14u : 19u)],f);
        }
        fputs(");",f);
    }
    fputs("return t;}\n",f);
}
