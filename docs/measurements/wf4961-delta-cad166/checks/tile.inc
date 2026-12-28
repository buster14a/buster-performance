static void generate_tile(FILE* f, unsigned index)
{
    static const unsigned pivot[] = {64,2048,8192,16384,32768,49152,65536,98304,131072,196608,258048,262144,360448,524288};
    unsigned n = pivot[index % 14u] + r(103u) - 48u;
    fputs("#define S1(x) #x\n#define S(x) S1(x)\n#define C(x) x,\n#define D(x) (x),\n"
          "#define A(x) C(x) D(x) C(x) D(x)\n#define Q(x) A(x) A(x) A(x) A(x)\n#define V(...) __VA_ARGS__,\n"
          "typedef struct { int a; } T;\nstatic inline int add(T t, int b) { return t.a + b; }\n",f);
    if(r(2u)==0)fputs("enum { v = (1 + 8) };\n", f);else fputs("#define v 9\n",f);
    unsigned mode = r(6u);
    static const char* text[] = {"1,2,3,4,5,6,7,8,","C(v) D(4) C(v) D(2) ","V(v,2,3,4) V(5,6,7,v) ","Q(v) ","(4),5,(v),1,","__LINE__,3,__COUNTER__,4,"};
    static const unsigned step[] = {16,16,20,4,12,8};
    for (unsigned j=0;n>0;++j)
    {
        unsigned room = n < 20736u ? n : 20736u;
        n -= room;
        fprintf(f, "int arr%u[] = {", j);
        while(room>=step[mode]) { fputs(text[mode], f); room-=step[mode]; }
        while(room>=2u) { fputs("3,", f); room-=2u; }
        fputs("7};\n", f);
        if(r(5u)==0) fprintf(f,"#line %u \"trial-%u.h\"\n", r(32000u)+1u,j);
        fprintf(f, "int f%u(T x) { return add(x,arr%u[v & x.a]); }\n", j, j);
    }
    const char* endings[] = {"","int i = );","int k[3]={C(0) C(1) ","int m = @;","unsigned t=2; /*", "int q = Q(", "int t = (1 ? 2 : 3);"};
    fputs("char *s = S(v);\n", f);
    fputs(endings[r(16u) % 12u < 7u ? 0u : (r(6u)+1u)], f);
}
