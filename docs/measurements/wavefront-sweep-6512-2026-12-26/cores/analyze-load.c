// Analyze the paired 9700X control experiment. Run in the directory containing the TSVs and groups.tsv.
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <math.h>
#include <string.h>

enum { WIDTHS=5, CPUS=8, CORPORA=2, ROUNDS=25, COPIES=8 };
static const int widths[WIDTHS]={1,2,4,8,1};
static const char* names[CORPORA]={"sqlite3","shell"};
typedef struct {
    long long ns[COPIES][ROUNDS];
    int rounds;
    double busy, ms, delta;
} Cell;
static Cell result[WIDTHS][CPUS][CORPORA];
static int compare(const void* a,const void* b)
{
    long long x=*(const long long*)a,y=*(const long long*)b;
    return (x>y)-(x<y);
}
static int index_of(int phase,int w)
{
    int i=phase==2?4:w==1?0:w==2?1:w==4?2:3;
    assert(widths[i]==w && (i==4?2:i?1:0)==phase);
    return i;
}
static void read_cpu(int cpu)
{
    char path[80];
    snprintf(path,sizeof path,"times-%d.tsv",cpu);
    FILE* f=fopen(path,"r");
    assert(f);
    int phase,width,core,r;
    char project[30];
    double busy=0;
    while(fscanf(f,"%d %d %d %29s %d %lf",&phase,&width,&core,project,&r,&busy)==6) {
        int i=index_of(phase,width),p=!strcmp(project,names[1]);
        assert(!strcmp(project,names[p]) && core==cpu && r>=1 && r<=ROUNDS && isfinite(busy));
        Cell* cell=&result[i][cpu][p];
        assert(++cell->rounds==r && (r==1||cell->busy==busy));
        cell->busy=busy;
        for(int k=0;k<COPIES;k++){
            long long other=0,own=0;
            assert(fscanf(f,"%lld %lld",&other,&own)==2 && other>0 && own>0);
            cell->ns[k][r-1]=own;
        }
        if(r==ROUNDS){
            double sum[2]={0};
            for(int k=0;k<COPIES;k++){
                qsort(cell->ns[k],ROUNDS,sizeof(long long),compare);
                sum[k%4==1||k%4==2]+=cell->ns[k][ROUNDS/2];
            }
            cell->delta=100*(sum[1]/sum[0]-1);
            cell->ms=(sum[0]+sum[1])*1.e-6/COPIES;
        }
    }
    assert(feof(f) && !fclose(f));
}
int main(void)
{
    for(int c=0;c<CPUS;c++)read_cpu(c);
    double time[WIDTHS]={0};
    int groups[WIDTHS]={0},mask[WIDTHS]={0};
    FILE* f=fopen("groups.tsv","r");
    int phase,w,first;
    double sec,elapsed;
    assert(f);
    while(fscanf(f," group %d %d %d %lf elapsed %lf",&phase,&w,&first,&sec,&elapsed)==5){
        int i=index_of(phase,w);
        assert(sec>0 && first>=0 && first<CPUS/w);
        time[i]+=sec;
        groups[i]++;
        for(int j=0;j<w;j++) {
            int cpu=first+j*(8/w);
            assert(!(mask[i] & (1<<cpu)));
            mask[i]|=1<<cpu;
        }
    }
    assert(feof(f)&&!fclose(f));
    FILE* csv=fopen("core-calibration.csv","w");
    assert(csv);
    fprintf(csv,"phase,workers,cpu,source,sibling_busy_pct,sibling_ok,mean_self_median_ms,aa_delta_pp,change_from_solo_pct,solo_cpu2_factor,normalized_ms,normalized_gap_vs_same_width_cpu2_pct,aa_shift_vs_solo_pp\n");
    puts("CPU  sqlite3 ms   shell ms   correction sqlite3/shell   shell gap using sqlite3 correction (%)");
    double worst=0,mean=0;
    for(int cpu=0;cpu<CPUS;cpu++){
        Cell* s=result[0][cpu];
        double sql=result[0][2][0].ms/s[0].ms,shell=result[0][2][1].ms/s[1].ms;
        double mismatch=100*(sql/shell-1);
        printf("%d     %9.5f  %9.5f        %.6f / %.6f         %+.4f\n",cpu,s[0].ms,s[1].ms,sql,shell,mismatch);
        worst=fmax(worst,fabs(mismatch));
        mean+=fabs(mismatch);
    }
    printf("Translation from sqlite3 to shell, excluding CPU 2: absolute mean %.3f%%, max %.3f%%\n",mean/7,worst);
    for(int i=0;i<WIDTHS;i++){
        if(i<4)assert(mask[i]==255 && groups[i]==8/widths[i]);
        if(!groups[i])continue;
        int n=0,positive=0,large=0,dirty=0,cleanLarge=0,cleanPositive=0;
        double hi=0,lo=0,absSum=0,shift=0,maxShift=0,maxGap=0,avgGap=0;
        double avg[2]={0},max[2]={0},min[2]={0};
        printf("width %d %s: %d groups %.3fs speedup %.3fx\n",widths[i],i==4?"repeat":"",groups[i],time[i],i==4?0:time[0]/time[i]);
        for(int c=0;c<CPUS;c++)for(int p=0;p<CORPORA;p++){
            Cell x=result[i][c][p],solo=result[0][c][p];
            if(!(mask[i]&(1<<c))){assert(x.rounds==0);continue;}
            assert(x.rounds==ROUNDS);
            int good=x.busy>=0 ? x.busy<=2 : c==2;
            double change=100*(x.ms/solo.ms-1),factor=result[0][2][p].ms/solo.ms;
            double gap=100*(x.ms*factor/result[i][2][p].ms-1);
            double diff=x.delta-solo.delta;
            fprintf(csv,"%s,%d,%d,%s,%.3f,%d,%.6f,%+.5f,%+.5f,%.8f,%.6f,%+.5f,%+.5f\n",i==4?"repeat":i==0?"solo":"parallel",widths[i],c,names[p],x.busy,good,x.ms,x.delta,change,factor,x.ms*factor,gap,diff);
            if(!good)printf("  sibling outside guard cpu %d %s %.3f%% A/A %+.3f pp\n",c,names[p],x.busy,x.delta);
            if(fabs(x.delta)>1) printf("  >1pp cpu %d %s %+.3f pp\n",c,names[p],x.delta);
            n++;
            dirty+=!good;
            positive+=x.delta>1;
            large+=fabs(x.delta)>1;
            cleanLarge+=good&&fabs(x.delta)>1;
            cleanPositive+=good&&x.delta>1;
            hi=fmax(hi,x.delta);
            lo=fmin(lo,x.delta);
            absSum+=fabs(x.delta);
            shift+=fabs(diff);
            maxShift=fmax(maxShift,fabs(diff));
            avgGap+=fabs(gap);
            maxGap=fmax(maxGap,fabs(gap));
            avg[p]+=change;
            if(n<=2)min[p]=max[p]=change;
            max[p]=fmax(max[p],change);
            min[p]=fmin(min[p],change);
            if(c==2||i==4)printf("  cpu%d %s %.5f ms (%+.2f%%), A/A %+.3f pp\n",c,names[p],x.ms,change,x.delta);
        }
        printf("  mean change sql %+.3f [%.3f,%.3f] shell %+.3f [%.3f,%.3f]\n",avg[0]*2/n,min[0],max[0],avg[1]*2/n,min[1],max[1]);
        printf("  A/A %.3f..%+.3f pp mean absolute %.3f pp; abs>1 %d/%d, +>1 %d; within sibling guard %d/%d, abs>1 %d, +>1 %d\n",lo,hi,absSum/n,large,n,positive,n-dirty,n,cleanLarge,cleanPositive);
        printf("  normalized vs CPU2 gap absolute mean/max %.3f/%.3f%%; A/A shift vs solo absolute mean/max %.3f/%.3f pp\n",avgGap/n,maxGap,shift/n,maxShift);
    }
    assert(!fclose(csv));
    return 0;
}
