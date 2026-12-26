#define main wfb_main
#include "../tools/wavefront/wf_bench.c"
#undef main
#include <assert.h>

int main(int argc, char **argv)
{
    int hist[26]={0}, full=0, passes=0, retests=0, mismatches=0, comparisons=0, near=0;
    double orig=0, cut=0, max_delta=0;
    for(int k=1;k<argc;k++){
        WfsSettings s=wfs_settings(argv[k]);
        int cells=0, saved=0, trials=0;
        double was=0, now=0;
        assert(!wfs_next(argv[k],&s,0).left);
        for(unsigned pass=0;pass<2;pass++) for(unsigned p=0;p<8;p++) for(unsigned c=0;c<s.corpus_count;c++){
            WfsCell cell={.corpus=c,.pad=p,.again=false};
            WfsRatio first=wfs_ratio(argv[k],&s,cell);
            if(pass && first.ratio<=BUSTER_WFS_LIMIT) continue;
            cell.again=pass;
            const char *path=wfb_text("%s/raw/%s.raw",argv[k],wfs_name(&s,cell));
            const char *rec=wfs_receipt(&s,cell);
            WfsRatio ref=wfs_ratio(argv[k],&s,cell);
            assert(ref.rounds==25 && ref.read);
            FILE *f=fopen(path,"r"),*out=tmpfile();
            assert(f && out);
            WfbPairSample xs[26*32]={0};
            WfbPairConfig cfg={.reps=25,.copies=wfs_copies(cell),.repeat=2,.sweep_receipt=rec};
            char l[1024]; int n=0, slots=8*cfg.copies, end=25;
            double t=0,b=0;
            while(fgets(l,sizeof l,f)){
                if(strncmp(l,"complete ",9)==0) break;
                unsigned long long dt=0;
                assert(sscanf(strstr(l,"wall_ns="),"wall_ns=%llu",&dt)==1);
                t+=dt*1e-9;
                if(n<slots*(end+1)){ b+=dt*1e-9; fputs(l,out); }
                if(strncmp(l,"first ",6)==0)continue;
                int r=n/slots, u=n%slots/2;
                xs[n]=(WfbPairSample){.wall_ns=dt,.round=r,.arm=u,.prev=n%2?u:(u+slots/2-1)%(slots/2)};
                n++;
                if(n%slots==0 && end==25 && wfs_pair_clear(&cfg,wfs_labels,4,xs,r))end=r;
            }
            assert(n==26*slots);
            fprintf(out,"%s rounds=%d\n",rec,end);
            rewind(out);
            WfsRatio got=wfs_read(out,rec,cfg.copies);
            assert(got.read && got.rounds==end);
            if ((got.ratio>1.01)!=(ref.ratio>1.01)) mismatches++;
            if(end<25) assert(ref.ratio < 1.0075 && got.ratio<1.0075 && !pass);
            if(!pass && ref.ratio>=1.0075 && ref.ratio<=1.0125)near++;
            double delta=fabs(ref.ratio-got.ratio);
            if(delta>max_delta)max_delta=delta;
            cells++; trials+=pass; hist[end]++; saved+=end<25;
            was+=t;now+=b;
            printf("cell %s %s %.6f %.6f %d %.6f %.6f\n",s.identity,wfs_name(&s,cell),t,b,end,ref.ratio,got.ratio);
            fclose(out);fclose(f);
        }
        printf("summary %s %-3s %d first, %d retries, %d short, %.2fs -> %.2fs (-%.1f%%)\n",s.identity,s.flag,cells-trials,trials,saved,was,now,100*(1-now/was));
        full+=cells-trials-saved;passes+=saved;retests+=trials;orig+=was;cut+=now;comparisons+=cells;
    }
    printf("total %d comparisons %d short %d full %d retries %d near %d changed, %.2f->%.2f (-%.1f%%), max shift %.4fpp\n",comparisons,passes,full,retests,near,mismatches,orig,cut,100*(1-cut/orig),100*max_delta);
    for(int i=13;i<=25;i+=2)printf("rounds %d %d\n",i,hist[i]);
    return mismatches!=0;
}
