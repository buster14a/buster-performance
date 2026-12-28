static void generate_def(FILE* f, unsigned index)
{
    FILE *h=fopen("probe.h","w");
    if(!h)exit(21);
    unsigned n=9u+r(160);
    unsigned prefix=r(9999999u);
    char keys[180][64];
    const char* builtins[]={"__STDC_VERSION__","__FILE__","__DATE__","__TIME__","__LINE__","__COUNTER__","__SIZEOF_DOUBLE__","__FLT_MIN__","__LDBL_MAX_EXP__","__VERSION__","__PTRDIFF_TYPE__","__builtin_signbit","_Atomic","__float128","__complex__","__imag__","_Float128","__imag","__real__","asm","main","__typeof__","__GNUC__","__typeof"};
    const char *reps[]={"", " 0", " 1", " 12345", " 12345U"," 0X88", " (-9)", " +", " ((99))", " FWD", " FORWARD_DATA_11", " __COUNTER__", " __LINE__", "(a) ((a)+4)", " 12 /*xx*/", " 1 /*\\\n*/", " x_12+3", " (99LU)"};
    FILE* file=index%3?f:h;
    fputs("#define FWD 317\n#define FORWARD_DATA_11 2\n",file);
    for(unsigned i=0;i<n;++i)
    {
        unsigned pick=r(index%4==0?16:128);
        if(pick==0 && i)strcpy(keys[i],keys[r(i)]);
        else if(pick==1)strcpy(keys[i],builtins[r(sizeof(builtins)/sizeof(*builtins))]);
        else if(pick==2)snprintf(keys[i],64,"X%u",r(32));
        else if(pick==3)snprintf(keys[i],64,"_%0*uZ%u", (int)(1+r(37)), prefix,i);
        else snprintf(keys[i],64,"N%07u_%u",prefix,i);
        if(pick==1&&r(2))fprintf(file,"#undef %s\n",keys[i]);
        fprintf(file,"#define %s%s\n",keys[i],reps[r(sizeof(reps)/sizeof(*reps))]);
    }
    const bool useheader=file!=f;
    fclose(h);
    if(useheader) fputs("#include \"probe.h\"\n",f);
    fputs("int array[] = {\n",f);
    for(unsigned i=0;i<n;i++)
    {
        const char* key=keys[i];
        if(!(index%7)&&!r(4))fprintf(f,"#undef %s\n",key);
        fprintf(f,"#if defined(%s)\n%u,\n#else\n0,\n#endif\n",key,i+1);
        if((index&1)==0 && !r(20))fprintf(f," (%s + 1),\n",key);
        if(!r(4))fprintf(f,"#undef %s\n#define %s 20\n%s,\n",key,key,key);
    }
    fputs("};\nint after = __COUNTER__;\n",f);
}
