// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#define main wf_test_entry
#include "wf_opt_b2_test.c"
#undef main
#define ROOM 1048576u
static uint32_t boff[ROOM],counts[ROOM];
static WfOptPhysMop ops[ROOM];
static void load(void* p, size_t n) {
    if (fread(p,1,n,stdin)!=n) abort();
}
static void skip(size_t n) {
    if (fseek(stdin, (long)n, SEEK_CUR))abort();
}
int main(void) {
    WfOptMopBinHdr h;
    load(&h,sizeof(h));
    skip((size_t)h.sym_count*sizeof(WfOptSymbol)+h.str_used);
    unsigned long all=0, flags=0, specials=0, params=0, ordinary=0, batches=0, first=0, slots=0, rem=0, branches=0, empties=0;
    for (unsigned f=0;f<h.func_count;f++) {
        WfOptMopBinFuncHdr g;load(&g,sizeof(g));
        if(g.pmop_count>ROOM||g.block_count>ROOM)abort();
        load(boff,g.block_count*4u);load(counts,g.block_count*4u);
        skip(12u*g.succ_count);
        load(ops,g.pmop_count*sizeof(*ops));skip(g.edge_mop_count*sizeof(*ops));
        for(unsigned i=0;i<g.pmop_count;i++) {
            const unsigned v=wf_ke_special[ops[i].op&127u];
            all++;
            flags+=(v&128u)!=0;
            specials+=v!=0;
            params+=ops[i].op==WF_MOP2_PARAM_IN;
        }
        for(unsigned b=0;b<g.block_count;b++) {
            unsigned i=boff[b],end=i+counts[b];
            if(i==end) continue;
            if(end>g.pmop_count) abort();
            if(b==0)i+=wf_ke_param_ops(ops+i,end-i);
            if(i==end) continue;
            unsigned o=ops[end-1].op;
            if(o==WF_MOP2_JCC||o==WF_MOP2_JMP||o==WF_MOP2_JMP_TABLE){ end--; branches++; }
            empties+=i==end;
            while(i<end) {
                unsigned n=end-i<4?end-i:4, j=0;
                for(;j<n&&wf_ke_special[ops[i+j].op&127u]==0;j++){}
                batches++;slots+=n;first+=!j;ordinary+=j;
                i+=j;
                if(j<n){
                    if(ops[i].op==WF_MOP2_ARG_MOV)do{i++;}while(i<end&&ops[i].op==WF_MOP2_ARG_MOV);
                    else i++;
                    rem++;
                }
            }
        }
    }
    if(fgetc(stdin)!=EOF||ferror(stdin)||all!=h.total_pmops) abort();
    printf("all %lu specials %lu inspect %lu params %lu branches %lu empty_body %lu plain %lu batches %lu loaded %lu start_special %lu expanded %lu\n",
           all,specials,flags,params,branches,empties,ordinary,batches,slots,first,rem);
    return 0;
}
