static void generate_links(FILE* f, unsigned index)
{
    FILE* const h = fopen("mylink.h","wb");
    if (h == NULL)
    {
        exit(12);
    }
    fputs("#define WEAK __attribute__((weak))\n"
          "#define VIS(name) __attribute__((visibility(#name)))\n", h);
    fclose(h);
    fputs("#include \"mylink.h\"\n", f);
    static const char* const v[] = {"","WEAK","VIS(hidden)","VIS(default)","VIS(protected)","VIS(internal)","VIS(hidden) WEAK","WEAK VIS(default)"};
    const unsigned n = 1u+r(35u);
    const unsigned flood = index % 32u == 0 ? 4200u + r(2400u) : 0u;
    for(unsigned i=0;i<n;++i)
    {
        if (index % 17u == 0 && !i) fputs("#pragma weak f0\n", f);
        fprintf(f, "extern int f%u(int) %s %s;\n", i, (index % 11u==0 && !i) ? "__asm__(\"target\")" : "", v[r(8u)]);
        fprintf(f, "extern int x%u %s;\n", i, v[r(8u)]);
        if(index % 19u == 0 && i==0) fputs("static int bad(int) WEAK;\n",f);
    }
    if (flood != 0u)
    {
        fputs("enum extras {",f);
        for(unsigned j=0;j<flood;++j) fprintf(f, "label_%u,",j);
        fputs("};\n", f);
        fputs("extern int long_name(int) VIS(hidden) WEAK;\n", f);
    }
    for(unsigned i=0;i<n;++i)
    {
        const unsigned k = r(8u);
        fprintf(f,"extern int f%u(int) %s;\n", i, v[k]);
        if(r(2u)) fprintf(f,"int x%u %s = %u;\n",i,v[r(8u)],i);
        if(r(2u)) fprintf(f,"%s int f%u(int a) { return x%u + a; }\n",v[r(8u)],i,i);
    }
    if (index%13u==0u) fputs("#pragma weak x0\n", f);
    if (index%7u==0u) fputs("int (*fun)(int) = f0;\n", f);
    fputs("int test(int x) { int ret = 0;\n", f);
    for(unsigned i=0;i<n;++i) fprintf(f, "ret += f%u(x) + x%u;\n",i,i);
    if (flood != 0u) fputs("ret += long_name(x);\n", f);
    fputs("return ret; }\n",f);
}
