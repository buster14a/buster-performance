static unsigned probe_id[2048][48];
static void generate_stamp(FILE* f, unsigned index)
{
    if (!probe_id[0][47])
    {
        unsigned counts[2048] = {0};
        unsigned todo = 2048*48;
        for (unsigned i=1;todo>0;++i)
        {
            char name[16];
            uint64_t k;
            snprintf(name,sizeof name,"h%07u",i);
            memcpy(&k,name,8);
            unsigned s=(unsigned)((k*UINT64_C(0x9e3779b97f4a7c15))>>53);
            if(counts[s] < 48) {probe_id[s][counts[s]++] = i; --todo;}
        }
    }
    const unsigned *p=probe_id[r(2048)];
    unsigned shift=1+r(46);
    unsigned run=1+r(48);
    fprintf(f,"#line %u \"v%s.c\"\n",1+r(900),index%2?"a":"b");
    if (index%64==0)
    {
        unsigned n=2500+r(3200);
        fputs("enum begin {",f);
        for(unsigned j=0;j<n;++j) fprintf(f,"z%u,",j);
        fputs("zz};\n",f);
    }
    fputs("#define CAT_(a,b) a##b\n#define CAT(a,b) CAT_(a,b)\nenum E{",f);
    for(unsigned i=0;i<48;++i) fprintf(f,"h%07u,",p[i]);
    fputs("end};\n",f);
    unsigned groups=1+r(6);
    for(unsigned g=0;g<groups;++g)
    {
        const unsigned m=r(48), q=r(48);
        if(m!=q) fprintf(f,"#define h%07u __LINE__\n",p[m]);
        fprintf(f,"#define h%07u h%07u\n",p[q],p[(q+shift)%48]);
        fprintf(f,"int table%u[] = {",g);
        const unsigned n=(index%32==0 ? 1024 : 1 + r(100));
        for(unsigned i=0;i<n;++i)
        {
            const unsigned v= (index&1) ? (i*shift+g)%run : r(run);
            switch(r(27))
            {
                case 0: fprintf(f,"CAT(h,%07u),",p[v]);break;
                case 1: fputs("__LINE__,",f);break;
                case 2: fputs("__COUNTER__,",f);break;
                case 3: fputs("sizeof(double),",f);break;
                default: fprintf(f,"h%07u,",p[v]); break;
            }
        }
        fputs("0};\n",f);
        if(m!=q) fprintf(f,"#undef h%07u\n",p[m]);
        fprintf(f,"#undef h%07u\n",p[q]);
    }
    if (index % 13 == 3) fputs("int bad = unknown_t;\n",f);
}
