#include <stdio.h>
int main(void)
{
    static const int widths[]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,39,64,128};
    static const struct { const char *name; const char *expression; } forms[]={
        {"equal","memcmp(a,b,%d) == 0"}, {"swapped","0 != __builtin_memcmp(a,b,%d)"},
        {"negated","!memcmp(a,b,%d)"}, {"condition","__builtin_memcmp(b,a,%d) ? 71 : 19"}, {"ordered","memcmp(a,b,%d)"},
    };
    puts("#include <string.h>\ntypedef int (*fn)(const unsigned char *, const unsigned char *);");
    for (unsigned f=0;f<sizeof forms/sizeof forms[0];f++) {
        for (unsigned i=0;i<sizeof widths/sizeof widths[0];i++) {
            printf("static int %s%d(const unsigned char *a, const unsigned char *b) { return ",forms[f].name,widths[i]);
            printf(forms[f].expression,widths[i]);
            puts("; }");
        }
        printf("const fn %s[] = {",forms[f].name);
        for (unsigned i=0;i<sizeof widths/sizeof widths[0];i++) printf("%s%s%d",i?",":"",forms[f].name,widths[i]);
        puts("};");
    }
    printf("const unsigned widths[] = {");
    for (unsigned i=0;i<sizeof widths/sizeof widths[0];i++) printf("%s%d",i?",":"",widths[i]);
    puts("};\nconst unsigned width_count = sizeof widths / sizeof widths[0];");
    puts("int effects(unsigned char *a, unsigned char *b) {\n"
         "  unsigned char *const l=a, *const r=b; unsigned k=0;\n"
         "  int x=(__builtin_memcmp(a++,b++,19) == (k++,0));\n"
         "  return a==l+1 && b==r+1 && k==1 && x==(__builtin_memcmp(l,r,19)==0); }\n"
         "int high(const unsigned char *a,const unsigned char *b) {return __builtin_memcmp(a,b,17)==((unsigned __int128)1<<64);}\n"
         "int nonzero(const unsigned char *a,const unsigned char *b) {return __builtin_memcmp(a,b,17)==1;}\n"
         "int truncated(const unsigned char *a,const unsigned char *b) {return (unsigned char)__builtin_memcmp(a,b,17)==0;}");
    return ferror(stdout)!=0;
}
