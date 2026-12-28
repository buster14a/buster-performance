static void generate_lex(FILE* f, unsigned index)
{
    static const char* const sample[] = {
        "int f(int x){ x<<=3; x>>=2; return x + --x - x++; }",
        "int f(int i){return i++ +++i;}",
        "int f(int i){return i +++ i+++i+++i;}",
        "int f(int i){return i+++ ++i;}",
        "int f(int i){return i<<=i>>=1;}",
        "int f(int i){return (i>>=1) >= (i>>=2);}",
        "int f(int i){return (i+++i)>>=1;}",
        "int f(int i){return (i<<=i) <= (i<<=2);}",
        "int f(int i){return i===i;}",
        "int f(int i){return i->i->i;}",
        "int f(int i){return (i==~i) && (i!=!i);}",
        "int a<:1:> = <%1%>;<::>",
        "int f(void){return 1+2+3+4+5+6+7+8+9+0+1+2+3+4+5+6+7+8+9+0+1+2+3+4+5+6+7+8+9+0+1+2+3+4+5+6+7+8+9+0+1+2+3+4+5+6+7+8+9+0+1+2+3+4+5+6+7+8+9+0;}",
        "int f(void){return 1+2+3+4+5+6+7+8+9+0+1+2+3+4+5+6+7+8+9+0+1+2+3+4+5+6+7+8+9+0+1+2+3+4+5+6+7+8+9+0+1+2+3+4+5+6+7+8+9+0+1+2+3+4+5+6+7+8+9+0 /*x*/+2;}",
        "int f(void){ return '\\''+1; }",
        "int f(void){ return '/'+'*'; }",
        "int f(void){ return '\\n'+('\\x40'=='@'); }",
        "int f(void){ return ' ' + L'b' + u'c'; }",
        "int f(void){ return sizeof(\"\" \"x\" \"\\n\" \"*\"); }",
        "int i=/*hello*/1/**/ + /*x*/ 2;",
        "int i=/*/  **/1/*\\\n*/ + /*x\\  \r\n*/ 2;",
        "int i=/* x *\\\n/1/**/ + /*x*\\\r\n/ 2;",
        "int i=/*\\\n/ **/1/**/ + /*x*/ 2;",
        "int i=/*x*/\n/**/\n/*x*\\\n/3;",
        "int i=// foo \\\n bar \n1;",
        "int i=/* \"a //* \n*/2;",
        "int i=1%3 + 0xff + 12e+3 + .3 +1.f;",
        "int h(int a,int b){ return (a<<=1)+ (b>>>1); }",
        "int h(int a,int b){ return (a<<=1) + (b>>=1); }",
        "int h(int a,int b){return a+++ --b -a/1;}",
        "int i<:2:> = <% 1,2 %>;",
        "int a[] = {1,2,3,4,0x05,0x06,0x07};",
        "int f(void){ int n = 0; n += 4u; return n>=1 && n!=0; }",
        "int f(int *p) {return (*p++ && !!*p) || (--*p&1);}",
        "const char *s = \"\\\"\"\"\\b\\n\\t\\xff\";",
        "char*s=\"\\\nhello\";",
        "#define CAT(a,b) a##b\nint CAT(foo,bar) = '\\0';",
        "/*hello*/#define X 2\nint a=X;",
        "/*hello*/\n#define X 2\nint a=X;",
        "int x=1;/* something\n*/#define X 2\nint a=X;",
        "int i = 1+*\\\n/3;",
        "int value=3; int x(void){return val\\\nue;}",
        "char*s=\"hello\nworld\";",
        "#if 0\n/*0*/\n#endif\nint x;",
        "int x = '';", "/* */ /*", "#if 0\n\\\n#endif\n",
        "char* s=u8\"a\"; int x = U'\\x61';", "#warning hello\nint i;"
    };
    unsigned j=index/128;
    const unsigned n=sizeof(sample)/sizeof(sample[0]);
    if ((j % 9) == 8)
    {
        static const unsigned lens[]={63,64,65,123,128,191,192,193,254,255,256,512,1023};
        unsigned len = lens[r(sizeof(lens)/sizeof(lens[0]))];
        fprintf(f,"%*sint ",(int)(index%128),"");
        for(unsigned k=0;k<len;k++) fputc('a',f);
        fputs(" = 1;\nint y(void){ return ",f);
        for(unsigned k=0;k<len;k++) fputc('a',f);
        fputs("; }\n",f);
    }
    else
    {
        char buf[1024]={0};
        const unsigned k=(j-j/9)%n;
        strcpy(buf,sample[k]);
        if (j>=n+n/8) {
            static const char mut[]="\r\n\\ \t+=*-/'>au:$\x80\xf4<|\"#^.()%&:0le";
            for(unsigned x=0;x<=j/n && x<5;x++)
                buf[r(strlen(buf))]=mut[r(sizeof(mut)-1)];
        }
        fprintf(f,"%*s%s\n",(int)(index%128),"",buf);
    }
}
