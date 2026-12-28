static void generate_rawbig(FILE* f, unsigned index)
{
    FILE* h = fopen("large-expand.h","wb");
    if (h == NULL)
    {
        exit(12);
    }
    generate_tile(h,index);
    if (fclose(h) != 0)
    {
        exit(13);
    }
    fputs("#define HAS_INCLUDE 1\n#include \"large-expand.h\"\n", f);
}
