static void generate_literal(FILE* f, unsigned index)
{
    static const char* const forms[] = {
        "\"\"","\"One\"", "\"abc\" \"def\"","\"long long long long long long long\"",
        "\"a1+<=>=||->%=++bc\"", "\"a\\tb\"", "\"//\"","\"/*\"", "\"ab\n\"", "\"é\"",
        "\"a\\\nb\"", "L\"wx\"", "U\"xyz\"", "u8\"ok\"", "u\"OK\"", "Q\"x\"",
        "\"a\"\"b\"","u8\\\n\"x\"", "\"a\\\"b\"", "\"a\"L\"b\"","\"\\x3E\"",
        "\"x\"\n\"y\"", "\"a\\0b\"", "\"abc\"/*def*/\"g\"", "\"\"/**/\"\"",
        "\"/* \"\" */\"", "\"/*x*/a//x\"", "\"X\\\\\"","\"\\377\"", "\"foo#'\"",
        "STR(foo)", "STR(\"ok\")", "\"abc\"\"\" \"x\"", "'\"'","'a'","'/'"
    };
    fputs("#define STR(x) #x\n",f);
    fprintf(f,"%*s",(int)(index%128),"");
    for(unsigned i=0;i<9;i++){
        if(r(5)==0)fprintf(f,"/*%*s*/",(int)r(128),"");
        if(r(4)==0)fprintf(f,"//%*s\n",(int)r(64),"");
        const char* a = forms[r(sizeof forms/sizeof *forms)];
        const char* b = forms[r(sizeof forms/sizeof *forms)];
        if (index & 1u) fprintf(f, "int p%u=sizeof(%s); ", i,a);
        else fprintf(f,"const void* q%u=%s%s; ",i,a,b);
    }
    fputs("\nint tail;\n",f);
}
