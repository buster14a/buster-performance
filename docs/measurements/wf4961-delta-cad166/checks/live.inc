static void generate_live(FILE* f, unsigned index)
{
    FILE* const h = fopen("interleave.h","wb");
    if (h == NULL)
    {
        exit(12);
    }
    const unsigned calls = index % 8u == 5u ? 80u : 2u + r(14u);
    const unsigned bad = index % 13u;
    fputs("#define SET(q) ((q)+1)\n"
          "#define VALUE 5\n"
          "#define MAT(q) ((q)*3u+VALUE)\n"
          "typedef struct {int a; long b;} Obj;\n"
          "#include \"interleave.h\"\n", f);
    for (unsigned i = 0; i < calls; i += 1)
    {
        fprintf(h,"#if (SET(%u)>0) && (VALUE+3==8)\n",i);
        fprintf(h,"enum E%u { k%u = sizeof(int[",i,i);
        const unsigned nest = r(10u);
        for (unsigned k = 0; k < nest; k += 1)
        {
            fputs("sizeof(char[",h);
        }
        fputs("MAT(2)",h);
        for (unsigned k = 0; k < nest; k += 1)
        {
            fputs("])",h);
        }
        fputs("]) + __builtin_offsetof(Obj,b) };\n#endif\n",h);
        fprintf(h,"int f%u(Obj* o, int y){ int a[k%u];int x=y;\n",i,i);
        const unsigned statements = 56u + r(110u);
        for (unsigned j = 0; j < statements; j += 1)
        {
            switch (r(5))
            {
                case 0:
                    fprintf(h,"a[%u]=SET(x);",j % 17u);
                    break;
                case 1:
                    fprintf(h,"x+=o->a+k%u;",i);
                    break;
                case 2:
                    fprintf(h,"x^=(int)(o->b*%u);",j);
                    break;
                case 3:
                    fputs("x+=MAT(y);",h);
                    break;
                default:
                    fprintf(h,"if(y==%u){x-=y;}",j);
                    break;
            }
        }
        if (bad == 3 && i + 1u == calls)
        {
            fputs("x+=o->z;",h);
        }
        fputs("return x;}\n",h);
    }
    if (fclose(h) != 0)
    {
        exit(13);
    }
    if (bad == 4)
    {
        fputs("enum { q=sizeof(int[1/0]) };\n",f);
    }
    fprintf(f, "int run(Obj* o) {return f%u(o,f0(o,3));}\n",calls-1u);
}
