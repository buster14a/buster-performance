static void node_path(FILE* f,unsigned rank,bool ptr)
{
    if(rank==0u)
    {
        fputs(ptr?(r(2u)?"a":"b"):(r(2u)?"x":"y"),f);
    }
    else if(r(4u)==0u)
    {
        fputc('(',f);
        node_path(f,rank-1u,ptr);
        fputc(')',f);
    }
    else if(!ptr || r(4u)==0u)
    {
        fputs(ptr?"(&":"(*",f);
        node_path(f,rank-1u,!ptr);
        fputc(')',f);
    }
    else
    {
        bool ind=r(4u)!=0u;
        node_path(f,rank-1u,ind);
        fputs(ind?"->":".",f);
        fputs(r(3u)?"next":"prev",f);
    }
}
static void generate_arc(FILE* f, unsigned index)
{
    fputs("typedef struct N N; typedef struct S { int k; unsigned b:5; long n; short q; volatile long t; int *p; } S;\n"
          "struct N { struct N *next,*prev; int k; S s; S *u; int g[8]; }; long h(long, long);\n"
          "long f(N *a, N *b, int v, int *p){ N x,y; S s; int k=0; long t=0;\n",f);
    static const char* const pre[] = {"","-","++","~","!","--","+","* &","~ -","! +","", "","-- ","&","++ + ","",""};
    static const char* const post[] = {"k","s.k","s.b","s.n","s.q","s.t","u->k","u->b","u->q","u->n","u->t","g[k]","bad","u->","s.p"};
    unsigned lim=2u+r(6u);
    for(unsigned i=0u;i<lim;++i)
    {
        unsigned ctx=r(9u);
        static const char* const begin[]={"if (","t=h(0,","t=h(","if (!(","","k=(","long w", "t+=","k="};
        static const char* const end[]={")t++;",");",",1);","))t--;", ";",");",";",";", ";"};
        fputs(begin[ctx],f);
        if(ctx==6u)fprintf(f,"%u=",i);
        unsigned g=r(6u)==0u ? r(15u) : r(3u);
        for(unsigned j=0u;j<g;++j)fputc('(',f);
        fputs(pre[r(index%6u?13u:17u)],f);
        unsigned wh=r(16u);
        if(wh<12u)
        {
            bool ptr=r(5u)!=0u;
            node_path(f,r(10u),ptr);
            fputs(ptr?"->":".",f);
            fputs(post[r(index%9u ? 12u : 15u)],f);
        }
        else if(wh==12u) fputs("(*p)",f);
        else if(wh==13u) fputs("v",f);
        else if(wh==14u) fputs("13",f);
        else fputs("s.k",f);
        for(unsigned j=0u;j<g;++j)fputc(')',f);
        if(r(5u)==0u)fputs(r(2u)?" + 2":" ? 3 : 7",f);
        fputs(end[ctx],f); fputc('\n',f);
    }
    fputs("return t+k;}\n",f);
}
