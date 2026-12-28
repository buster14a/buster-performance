static void generate_tree(FILE* f, unsigned i)
{
    static const char* const types[] = { "int","unsigned","long","unsigned long","short","unsigned short","signed char","unsigned char","_Bool","double","float","const volatile int" };
    static const char* const ops[] = {"+","-","*","/","%","==","!=","<","<=",">",">=","&","^","|","<<",">>","=","*=","/=","%=","+=","-=","<<=",">>=","&=","^=","|="};
    static const char* const atoms[] = {"u","v","w","s.x","s.y","t.z","t.x","a->y","a->z","b->x","b->z","p","q","s.p","a->p","0","1","2","2147483647","V","A","B","3","d"};
    const unsigned mode = r(12);
    const unsigned n = 1u+r(10);
    const unsigned nt = mode==8u ? 12 : (mode%2u?3:9);
    const char* t1=types[r(nt)], *t2=types[r(nt)], *t3=types[r(nt)];
    fprintf(f,"enum { V=5, A=-3, B=99 }; typedef struct S { %s x; %s y; %s z; int *p; } S;\n",t1,t2,t3);
    fprintf(f,"extern int h(int,...); long f(%s u,%s v,%s w,S *a,S *b,int *p,int *q) { S s=*a,t=*b; int d=2; ",t1,t2,t3);
    const unsigned cat = r(8);
    if(cat==0)fputs("if (",f);
    if(cat==1)fputs("return ",f);
    if(cat==2)fputs("return h(u, v, w, v, w, d, ",f);
    if(cat==3)fputs("return d ? ",f);
    if(cat==4)fputs("do { d++; } while (",f);
    if(cat==5)fputs("return p[",f);
    if(cat==6)fputs("d = ",f);
    for(unsigned z=0;z<n;z++)
    {
        const unsigned choose = mode==1||mode==2? r(3) : mode==3 ? r(11) : mode==7 ? r(24) : r(20);
        if(choose==19 && i%128==0)fputs("bogus",f);
        else if(choose==18 && i%128==1)fputs("a->oops",f);
        else fputs(atoms[choose],f);
        if(z+1==n)break;
        const unsigned which = mode==0 ? 16 : mode==3?16+r(11):mode==1 ? r(16):r(27);
        fprintf(f," %s ",ops[which]);
    }
    if(cat==0)fputs(") ++d",f);
    if(cat==2 || cat==4)fputs(")",f);
    if(cat==3)fputs(" : u",f);
    if(cat==5)fputs("]",f);
    fputs("; return d; }\n",f);
}
