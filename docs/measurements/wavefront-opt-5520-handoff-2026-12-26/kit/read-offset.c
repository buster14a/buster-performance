// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Median of three trials per line, then mean across four lines.
#include <stdio.h>
#include <string.h>
struct measure
{
    char arm[16], name[64];
    unsigned at, n;
    double t[64][4][3];
};
static struct measure a[256];
int main(void)
{
    char arm[16], name[64];
    unsigned off,n,r,l,p,nm=0;
    unsigned long long ns;
    double t;
    while(scanf("%15s %63s %u %u %u %u %u %llu %lf",arm,name,&off,&n,&r,&l,&p,&ns,&t)==9)
    {
        if(p>63||l>3||r>2||off>63) return 1;
        unsigned i=0;
        while(i<nm&&(strcmp(a[i].arm,arm)||strcmp(a[i].name,name))) i++;
        if(i==nm)
        {
            if(nm>=256)return 1;
            strcpy(a[i].arm,arm);
            strcpy(a[i].name,name);
            a[i].at=off;
            a[i].n=n;
            nm++;
        }
        if(a[i].at!=off||a[i].n!=n||a[i].t[p][l][r]||t<=0.) return 1;
        a[i].t[p][l][r]=t;
    }
    puts("arm\tname\tlength\tplaced\tplaced_ns\tbest\tworst\tmean64\tmean4");
    fprintf(stderr,"arm\tname\toffset\tmean\n");
    for(unsigned i=0;i<nm;i++)
    {
        double min=1e9,max=0.,sum=0.,four=0.,one=0.;
        for(p=0;p<64;++p)
        {
            double value=0.;
            for(l=0;l<4;l++)
            {
                double* v=a[i].t[p][l];
                double lo=v[0],hi=v[0],s=v[0];
                if(v[0]<=0.)return 1;
                for(r=1;r<3;r++)
                {
                    if(v[r]<=0.)return 1;
                    if(v[r]<lo)lo=v[r];
                    if(v[r]>hi)hi=v[r];
                    s+=v[r];
                }
                value+=(s-lo-hi)*.25;
            }
            if(value<min)min=value;
            if(value>max)max=value;
            sum+=value;
            if(p==a[i].at)one=value;
            if(p%16==0)four+=value;
            fprintf(stderr,"%s\t%s\t%u\t%.6f\n",a[i].arm,a[i].name,p,value);
        }
        printf("%s\t%s\t%u\t%u\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\n",a[i].arm,a[i].name,a[i].n,a[i].at,one,min,max,sum/64,four/4);
    }
    return ferror(stdin)||!nm;
}
