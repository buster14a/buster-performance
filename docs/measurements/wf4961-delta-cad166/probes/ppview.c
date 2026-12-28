#include <stdint.h>
#include <stdio.h>
int main(int argc, char **argv)
{
    FILE *f[8];
    uint64_t counts[8][512];
    int ok = 1;
    for (int j=1; j<argc && j<8; ++j)
    {
        f[j]=fopen(argv[j],"rb");
        ok &= f[j] && fread(counts[j],4096,1,f[j]);
        if (f[j]) fclose(f[j]);
    }
    if(ok)
    {
        for(int p=0; p<51; ++p)
        {
            uint64_t sum=0;
            for(int j=1;j<argc && j<8;++j)
            {
                for(int i=0;i<10;++i) sum+=counts[j][p*10+i];
            }
            if(sum)
            {
                printf("%3d",p*10);
                for(int j=1;j<argc && j<8;++j)
                {
                    for(int i=0;i<7;++i) printf(" %lu",counts[j][p*10+i]);
                    printf(" |");
                }
                puts("");
            }
        }
    }
    return !ok;
}
