static void generate_hull(FILE* f, unsigned index)
{
    static const unsigned edges[] = {4, 28, 62, 128, 293, 443, 447, 450, 871, 884, 899, 1087, 1260, 1875, 3650, 7912};
    FILE* const h = fopen("hull.h","wb");
    if (h == NULL)
    {
        exit(12);
    }
    fputs("#define GET(p) ((p).a)\n", h);
    fclose(h);
    fputs("#include \"hull.h\"\n", f);
    const unsigned shift = r(17);
    const unsigned blocks = index % 8u ? r(9) : edges[r(sizeof(edges)/sizeof(edges[0]))] + shift;
    fputs("#define INC(x) ((x)+1)\n"
          "#define RULE _Pragma(\"pack(push,1)\")\n"
          "#define END _Pragma(\"pack(pop)\")\n"
          "#define S(x) #x\n"
          "typedef struct { int a; unsigned long b; } Pair;\n"
          "static inline long child(Pair p, long y) {\n"
          "if (p.b) { if (p.a <= 0) return y; y++; }\n"
          "y -= 2; if (y<0) { for (int j=0;j<3;j++) y+=j; }\n"
          "return y + p.a; }\n", f);
    if (index % 2u == 0) fputs("#define FIELD x->b\n", f);
    if (index % 3u == 0) fputs("RULE\nstruct AA {char a; long y;};\nEND\n", f);
    if (r(4u)==0u) fputs("static int k[] = {1,2,3,4,5,6};\n", f);
    fputs("static inline long f1(Pair *x, long y) {\n",f);
    const unsigned div = 1u+r(391u);
    for(unsigned i=0;i<blocks;i+=1u)
    {
        if (i%div==0u)
        {
            if(index%5u==0u) fputs("\n#define SWITCH 1\n",f);
            if(index%7u==0u) fputs("\n_Pragma(\"GCC diagnostic ignored \\\"-Wunused-variable\\\"\")\n",f);
        }
        fputs(i%4u ? "y=INC(y) + x->a;\n" : "y += (x->b > 0);\n", f);
    }
    const unsigned n = 1u+r(14u);
    for(unsigned i=0;i<n;i+=1u) fputs("if(x->a){ y-=x->b; }\ny+=4;\n", f);
    if(index%13u==0u) fputs("if (x) { y++; } undeclared_name += x->a;\n",f);
    if(index%19u==0u) fputs("y = ;\n",f);
    fputs("if(y) { return child(*x,y); }\ny-=3; return y; }\n",f);
    if(index%23u!=0u) fputs("long run(Pair *x,long z) { return f1(x, z); }\n", f);
    if(index%11u==0u) fputs("const char *name = S(a test string);", f);
}
