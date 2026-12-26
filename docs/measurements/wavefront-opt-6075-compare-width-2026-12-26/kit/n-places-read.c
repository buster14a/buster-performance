// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// arm k r kernel elapsed_s checksum + watch columns. See n-pads for addresses.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { ARMS=2, LAYOUTS=16, RUNS=4, BENCHES=4, METRICS=6 };
static const char* const bench[] = {"t1_matmul_f32_480","t1_matmul_f64_480","t4_lut16_4096","t4_lut256_4096"};
static const char* const event[] = {"kernel_ms","wall_ms","cycles","instructions","branches","misses"};
static double times[ARMS][LAYOUTS][BENCHES][METRICS][RUNS];
static double med[ARMS][LAYOUTS][BENCHES][METRICS];
static void check(int ok)
{
    if (!ok) abort();
}
static int compare(const void* a, const void* b)
{
    const double x=*(const double*)a, y=*(const double*)b;
    return (x>y)-(x<y);
}
int main(void)
{
    int k,r;
    char a[16],name[64],hash[32];
    double t,v[17];
    while (scanf("%15s%d%d%63s%lf%31s",a,&k,&r,name,&t,hash)==6)
    {
        int i=0;
        while (i<BENCHES && strcmp(name,bench[i])) i++;
        const int j=!strcmp(a,"b4f")?0:!strcmp(a,"n6")?1:ARMS;
        check((unsigned)k<LAYOUTS&&(unsigned)r<RUNS&&i<BENCHES&&j<ARMS&&t>0&&times[j][k][i][0][r]==0);
        for (int s=0;s<17;s++) check(scanf("%lf",&v[s])==1);
        times[j][k][i][0][r]=t*1000;
        times[j][k][i][1][r]=v[0]*1e-6;
        for (int m=0;m<4;m++)
        {
            check(v[5+m*3]>0 && v[7+m*3]>=0.995*v[6+m*3] && v[6+m*3]>0);
            times[j][k][i][2+m][r]=v[5+m*3];
        }
    }
    check(feof(stdin));
    puts("kernel\tmetric\tmatch\tcount\tmain\tcandidate\tpercent_time_or_count\tmin_change_pct\tmax_change_pct");
    fprintf(stderr,"kernel\tmetric\tmain_k\tn6_k\tmain\tcandidate\tchange_pct\n");
    for (int i=0;i<BENCHES;i++)
    {
        for (int m=0;m<METRICS;m++)
        {
            for (int j=0;j<ARMS;j++)
            {
                for (int k=0;k<LAYOUTS;k++)
                {
                    double* s=times[j][k][i][m];
                    qsort(s,RUNS,sizeof(double),compare);
                    check(s[0]>0);
                    med[j][k][i][m]=(s[1]+s[2])*0.5;
                }
            }
            for (int d=0;d<2;d++)
            {
                const int n=LAYOUTS-d;
                double x=0,y=0,lo=1e9,hi=-1e9;
                for (int k=0;k<n;k++)
                {
                    const double a=med[0][k][i][m];
                    const double b=med[1][k+d][i][m];
                    const double q=100*(b/a-1);
                    x+=log(a); y+=log(b);
                    if (q<lo) lo=q;
                    if (q>hi) hi=q;
                    fprintf(stderr,"%s\t%s\t%d\t%d\t%.6f\t%.6f\t%+.5f\n",bench[i],event[m],k,k+d,a,b,q);
                }
                printf("%s\t%s\t%s\t%d\t%.6f\t%.6f\t%+.5f\t%+.5f\t%+.5f\n",bench[i],event[m],d?"address":"pad",n,exp(x/n),exp(y/n),100*(exp((y-x)/n)-1),lo,hi);
            }
        }
    }
    return 0;
}
