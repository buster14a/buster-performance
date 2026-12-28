static void generate_inread(FILE* f, unsigned index)
{
    FILE *h=fopen("fresh.h","w");
    if(!h)exit(9);
    fprintf(h,"#define HEADER_VALUE %u\n",r(1200000u));
    fclose(h);
    static const unsigned pivot[] = {64,128,4096,8192,16384,32768,65536,65536,65536};
    int target=(int)pivot[index % 9u]+(int)r(35u)-17;
    if(r(2u)==0u)fputs("#include \"fresh.h\"\n",f);
    else fputs("#define HEADER_VALUE 51\n",f);
    if(index%43u==0u)fputs("#define BAD \\ \n",f);
    int end = (int)r(10u);
    const char* text=end<8 ? "int k=HEADER_VALUE;" : end==8 ? "int k=@;" : "int k=2; /*";
    const char* tail=r(2u)==0u ? "\n" : "";
    int gap=target-(int)ftell(f)-(int)strlen(text)-(int)strlen(tail);
    while(gap>=64)
    {
        fwrite("                                                                ",1,64,f);
        gap-=64;
    }
    while(gap-->0)fputc(' ',f);
    fputs(text,f);
    fputs(tail,f);
}
