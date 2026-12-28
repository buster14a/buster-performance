static void generate_raw(FILE* f, unsigned index)
{
    static const unsigned pivot[] = {
        2048, 4096, 8128, 8192, 8256, 9216, 10240, 12224, 12288, 12352, 14144,
        14336, 14400, 16384, 18432, 24512, 24576, 32768, 49088, 49152, 49216, 64512
    };
    static const char* const text[] = {
        "x+=3;", "M(8)", "N(x)", "x=(x<<2)^4;", "O(11)", ";", "x++;", "x+=Q;"
    };
    static const unsigned step[] = {4,4,4,10,4,1,3,4};
    const unsigned mode = (index/22u)%8u;
    unsigned n = pivot[index%22u] + r(193u) - 96u;
    FILE* h = fopen("raw-rows.h","wb");
    if (h == NULL)
    {
        exit(12);
    }
    fputs("#define M(y) x+=y;\n#define N(q) q++;q+=4;q*=2;\n#define O(z)\n"
          "#define Q 3\n#define PACK _Pragma(\"pack(push,1)\")\n#include \"raw-rows.h\"\n", f);
    fputs("static int inner(int x){\n", h);
    const unsigned cut = r(12u);
    while (n >= step[mode])
    {
        if (cut == 0u && n%1024u==0u)
        {
            fputs("\n#define X 1\n", h);
        }
        fputs(text[mode],h);
        n -= step[mode];
    }
    fputs("return x;}\n",h);
    if (cut == 1u)
    {
        fputs("PACK struct S{char c;long x;};\n#pragma pack(pop)\n",h);
    }
    if (cut >= 8u)
    {
        fputs("M(", h);
        fputs("7)\n", f);
    }
    if (cut == 2u)
    {
        fputs("typedef int T;\n#if 0\n",h);
    }
    if (cut == 3u)
    {
        fputs("int array[10]={2,",h);
        fputs("3,4,5};\n", f);
    }
    if (fclose(h) != 0)
    {
        exit(13);
    }
    fputs("int g(int x){ return inner(x) + Q; }\n",f);
}
