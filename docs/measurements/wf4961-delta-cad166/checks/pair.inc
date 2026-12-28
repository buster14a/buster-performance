static void generate_pair(FILE* f, unsigned index)
{
    static const char* const ts[] = {
        "_Bool","unsigned char","signed char","unsigned short","short","int",
        "unsigned","long","unsigned long","enum E","float","double",
        "const char *","long *","void *","struct S *","int **","_Atomic int",
        "char","long long","__int128","volatile short","union U *"
    };
    static const char* const ops[] = {
        "+","-","*","/","%","^","&","|","<<",">>","&&","||","==","!=","<",">","<=",">=",
        "=","=","=","=","+=","-=","*=","|=","<<=",">>=","=",","
    };
    unsigned nt = sizeof(ts)/sizeof(*ts);
    const char* x = ts[(index/23u)%nt];
    const char* y = ts[index%nt];
    const char* z = ts[r(nt)];
    fprintf(f, "enum E { AA, BB }; struct S { %s a; %s b; }; union U { %s c; %s d; };\n",x,y,x,y);
    fprintf(f, "long f(%s a,%s b,%s c,struct S *p, union U *q, %s* px, %s* py){\n",x,y,z,x,y);
    fputs("long r=0;\n", f);
    static const char* const lhs[] = {"a","b","p->a","p->b","q->c","q->d","*px","*py","c","r"};
    static const char* const rhs[] = {"a","b","p->a","p->b","q->c","q->d","*px","*py","c","r","0","-1","1U","0x100000000ul","0x7fffffffl","-2147483647","0xff","17","11","3","~0u","1.0f","0u","(void *)0","(char)9"};
    for (unsigned j = 0; j < 1u+index%9u; ++j)
    {
        const char* l = lhs[r(10u)];
        const char* a = rhs[r(sizeof(rhs)/sizeof(*rhs))];
        const char* b = rhs[r(sizeof(rhs)/sizeof(*rhs))];
        const char* op = ops[r(sizeof(ops)/sizeof(*ops))];
        if (r(3u) == 0u) fprintf(f,"%s %s %s;\n",l,op,a);
        else if (r(2u) == 0u) fprintf(f,"r+=(long)(%s %s %s);\n",l,op,a);
        else fprintf(f,"if(%s %s %s) %s=%s; else r+=(long)(%s %s %s);\n",l,op,a,l,b,l,op,b);
    }
    fprintf(f,"return r+(long)a+(long)b+(long)c; }\n");
}
