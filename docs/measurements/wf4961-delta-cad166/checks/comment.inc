static void generate_comment(FILE* f, unsigned index)
{
    static const char* const forms[] = {
        "/**/","/*/**/*","/*/x*/","/*\\\n*/","/* *\\\n/", "/* *\\ \n/",
        "/*x/*\\\n/ a */", "/*x*//**/", "/*///**/", "/*x*///x\n",
        "// x */\n", "// /*ab**/\n", "// x\\\ny\n","/**/ /*/x*/", "/*\r\n*/",
        "/*\n# define TEST x\n*/","/* /** xx */", "// /*\\ \n*/\n",
        "/* \" '*' */", "/* \\?\\?/ */", "/* *\\\r\n/", "/\\\n* x */",
        "/**/*", "// */**/\n", "/*/#include \"x\"*/", "/*/ */", "/*\v*/"
    };
    static const char* const token[] = {"int a%d; ", "const char *s%d=\"abc/*XX*/\"; ",
        "int f%d(int x){return x*/*y*/2;} ", "int g%d(void){return __LINE__;} ",
        "char z%d='*'; ", "int h%d(int u){return u/**//**/+1;} "};
    if(index == 0) {
        fputs("/*x*/ int a; /*/y*/ int b; /* zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz*/ int c;\n",f);
        return;
    }
    fprintf(f,"%*s",(int)(index%128),"");
    for(int i=0;i<8;i++){
        if(r(4)==0)fprintf(f,"/*%*s*/",(int)r(385),"");
        if(r(6)==0)fprintf(f,"//%*s\n",(int)r(127),"");
        fputs(forms[r(sizeof forms/sizeof *forms)],f);
        if(r(2))fputs(forms[r(sizeof forms/sizeof *forms)],f);
        fprintf(f,token[r(sizeof token/sizeof *token)],i);
    }
    fputs("\nint tail;\n",f);
}
