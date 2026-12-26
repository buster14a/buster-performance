// Read the existing sweep. Compare the early pair, late pair and opposite predecessor separately.
// Build with the same include path and compiler options as wall.c.
#define main wf_bench_original_main
#include "wf_bench.c"
#undef main

int main(int argc, char **argv)
{
    if (argc != 2) wfb_corpora_die("split SWEEP");
    const WfsSettings s = wfs_settings(argv[1]);
    puts("project\tfirst_head/main\tsecond_head/main_again\tafter_other\tpads_both_faster\tpads_other_faster");
    double total[3]={0};
    for (uint32_t i=0;i<s.corpus_count;++i)
    {
        const char *name = s.corpora[i];
        double mean[3]={0};
        unsigned both=0, other=0;
        for (unsigned j=0;j<8;++j)
        {
            WfsCell cell = { .pad = j, .corpus = i };
            const char *path = wfb_text("%s/raw/%s.raw",argv[1],wfs_name(&s,cell));
            FILE *file=fopen(path,"r");
            if (!file) wfb_corpora_die("open %s",path);
            char line[512];
            uint64_t times[16][25]={0};
            unsigned n=0;
            while (fgets(line,sizeof(line),file))
            {
                if (strncmp(line,"sample ",7)) continue;
                unsigned round,slot;
                unsigned long long ns;
                if (sscanf(line,"sample round=%u slot=%u label=%*s prev=%*s state=%*s wall_ns=%llu",&round,&slot,&ns)!=3 ||
                    slot != n%16 || round!=n/16+1 || round>25 || !ns) wfb_corpora_die("invalid row %s",path);
                times[slot][round-1]=ns;
                ++n;
            }
            if (n!=400 || ferror(file) || fclose(file)) wfb_corpora_die("incomplete %s",path);
            double t[8];
            for (unsigned k=0;k<8;++k)
                t[k]=0.5*(wfb_median_u64(times[k],25)+wfb_median_u64(times[k+8],25));
            mean[0]+=t[3]/t[1];
            mean[1]+=t[5]/t[7];
            mean[2]+=(t[2]+t[4])/(t[0]+t[6]);
            both+=t[3]<t[1] && t[5]<t[7];
            other+=t[2]+t[4]<t[0]+t[6];
        }
        printf("%s\t%.6f\t%.6f\t%.6f\t%u\t%u\n",name,mean[0]/8,mean[1]/8,mean[2]/8,both,other);
        for(unsigned j=0;j<3;++j) total[j]+=log(mean[j]/8);
    }
    fprintf(stderr,"Geomean gains (%%) %.3f %.3f %.3f\n",
        expm1(-total[0]/s.corpus_count)*100,expm1(-total[1]/s.corpus_count)*100,expm1(-total[2]/s.corpus_count)*100);
    return 0;
}
