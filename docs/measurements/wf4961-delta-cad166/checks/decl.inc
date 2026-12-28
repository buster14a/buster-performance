static void generate_decl(FILE* f, unsigned i)
{
    static const char* const types[] = { "int","unsigned","long","unsigned long","short","unsigned short","signed char","unsigned char","_Bool","double","float","const volatile int","int *","int **","S","S *","char","volatile int *","void","__int128","long double", "char __attribute__((aligned(16)))" };
    static const char* const fn[][2]={ {"typedef int T[6];","T t;"},{"typedef int(*T)(int);","T t=0;"},{"typedef const int T;","T *t=0;"},{"typedef struct S T;","T t={0};"},{"typedef volatile int T;","T t=x;"},{"typedef int T;","T t=x;"},{"typedef long long T;","T *t=0;"},{"typedef int T;","T t=5, u=2;"},{"typedef int T;","T * t, u=x;"},{"typedef int T;","int T=x; int y=2; T * y;"},{"typedef int T;","int T=x; int y=2; T * y + x;"},{"typedef int T;","T x0; T *t=&x0;"},{"typedef long T;","T *t,*a=(T*)g(x);"},{"typedef unsigned T;", "T t __attribute__((unused))=0;"} };
    unsigned j=r(sizeof(fn)/sizeof(*fn));
    fprintf(f,"typedef struct S { int x,y; struct S *z; } S; int g(int); %s typedef %s U;\n",fn[j][0],types[r(sizeof(types)/sizeof(*types))]);
    fprintf(f,"int test(int x) { ");
    for(unsigned z=0,m=r(23);z<m;++z)fputs("x++;",f);
    if(i%5==1) fputs("if(x){",f);
    fputs(fn[j][1],f);
    if(i%5==1) fputs("}",f);
    switch(r(17))
    {
        case 0:fputs("U u;",f);break;
        case 1:fputs("U u=0;",f);break;
        case 2:fputs("U * u=0,v;",f);break;
        case 3:fputs("U **u;",f);break;
        case 4:fputs("U u={0};",f);break;
        case 5:fputs("U u=* (U*)g(x);",f);break;
        case 6:fputs("U *u, *v, *w;",f);break;
        case 7:fputs("for(U j=0;j<x;++j)x--;",f);break;
        case 8:fputs("U* u=(U*)0; x+=!!u;",f);break;
        case 9:fputs("U* u; U** v=&u;",f);break;
        case 10:fputs("U a; { typedef int U; U b=3; x=b; } U b;",f);break;
        case 11:fputs("U a; { int U=1,c=3; U * c; } U *b;",f);break;
        case 12:fputs("int a=sizeof(U); x+=a;",f);break;
        case 13:fputs("int *a=&x; x=*a+1;",f);break;
        case 14:fputs("U *u; x+=sizeof(*u);",f);break;
        case 15:fputs("U *u; { U *v=u; x+=v!=u; }",f);break;
        default:fputs("int u; { U *u; }",f);
    }
    if(i%23==1)fputs("U invalid = ;",f);
    if(i%23==2)fputs("T invalid ",f);
    if(i%23==3)fputs("U *invalid = undeclared;",f);
    fputs("return x; }\n",f);
}
