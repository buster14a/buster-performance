static void generate_overflow(FILE* f, unsigned index)
{
    static const unsigned pivot[] = {
        63, 3584, 4096, 4800, 5040, 5056, 5104, 5120, 5136, 5184, 5248, 7040, 8192,
        12288, 12352, 16384, 49152, 51072
    };
    static const unsigned span[] = {
        0, 1024, 32768, 61440, 81920, 92160, 106496, 108544, 126976,
        131072, 147456, 196608, 262144, 524288
    };
    const unsigned ntoks = pivot[index%18u] + r(91u) - 46u;
    unsigned pad = span[(index/18u)%14u]+r(384u);
    const char* const files[3] = { "pre.h", "mid.h", "post.h" };
    fputs("#define A(q) ((q)+1)\n#define K 2\n", f);
    for (unsigned i=0;i<3;i++)
    {
        FILE* h = fopen(files[i],"wb");
        if (h == NULL)
        {
            exit(13);
        }
        unsigned bytes = i==2 ? pad : r(pad+1u);
        pad -= bytes;
        fputs("/*", h);
        char block[256];
        memset(block,'!',sizeof(block));
        while (bytes>=sizeof(block))
        {
            fwrite(block,1,sizeof(block),h);
            bytes -= sizeof(block);
        }
        fwrite(block,1,bytes,h);
        fprintf(h,"*/\n#ifndef SEEN%u\n#define SEEN%u 1\n",i,i);
        if (i==0)
        {
            fputs("struct S {int x,y;};\nstatic inline int add(struct S a){return A(a.x)+a.y;}\n",h);
        }
        if (i==1)
        {
            fputs("static int test(int x) {",h);
            unsigned left = ntoks;
            while (left>=32u)
            {
                fputs("x+=K;x-=1;x+=K;x-=1;x+=K;x-=1;x+=K;x-=1;",h);
                left -= 32u;
            }
            while(left>0u)
            {
                fputc(';',h);
                left -= 1u;
            }
            fputs("return x;}\n",h);
        }
        if (i==2)
        {
            fputs("#pragma pack(push,1)\nstruct P {char c;int x;};\n#pragma pack(pop)\n"
                "extern const char* desc;\n#define Z(q) A(q)\n",h);
        }
        fputs("#endif\n",h);
        if (fclose(h)!=0)
        {
            exit(14);
        }
        fprintf(f,"#include \"%s\"\n",files[i]);
        if(r(2)) fprintf(f,"#include \"%s\"\n",files[i]);
    }
    fprintf(f, "int use(struct S s){return sizeof(struct P)+Z(test(add(s)))%s;}\n",
            index%7u==2u ? "+missing" : "");
}
