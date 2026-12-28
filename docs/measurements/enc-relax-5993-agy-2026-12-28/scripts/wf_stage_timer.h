
#pragma once
#include <stdio.h>
#include <stdint.h>
#include <x86intrin.h>

typedef struct WfStageStats {
    uint64_t t_b1;
    uint64_t t_b2;
    uint64_t t_emit;
    uint64_t t_enc_init;
    uint64_t t_enc_job;
    uint64_t t_enc_lanes;
    uint64_t t_enc_branches;
    uint64_t t_enc_relax;
    uint64_t t_enc_pack;
    uint64_t t_enc_places;
    uint64_t t_append;
    uint64_t fn_count;
    uint64_t op_count;
} WfStageStats;

static WfStageStats wf_st;

static inline uint64_t wf_st_tsc(void) {
    unsigned aux = 0;
    return __rdtscp(&aux);
}
static void wf_st_print(uint64_t compile_tsc) {
    double ops = wf_st.op_count ? (double)wf_st.op_count : 1.0;
    uint64_t enc_tot = wf_st.t_enc_init + wf_st.t_enc_job;
    uint64_t sub_sum = wf_st.t_enc_lanes + wf_st.t_enc_branches + wf_st.t_enc_relax + wf_st.t_enc_pack + wf_st.t_enc_places;
    fprintf(stderr, "Compile=%7.2fM | B2=%6.2fM | Emit=%5.2fM | EncInit+Job=%5.3fM (%.2f/op) [init=%.3fM job=%.3fM | lanes=%.3fM br=%.3fM rel=%.3fM pack=%.3fM plc=%.3fM sum=%.3fM] | App=%5.2fM\n",
            compile_tsc/1e6, wf_st.t_b2/1e6, wf_st.t_emit/1e6,
            enc_tot/1e6, enc_tot/ops, wf_st.t_enc_init/1e6, wf_st.t_enc_job/1e6,
            wf_st.t_enc_lanes/1e6, wf_st.t_enc_branches/1e6, wf_st.t_enc_relax/1e6,
            wf_st.t_enc_pack/1e6, wf_st.t_enc_places/1e6, sub_sum/1e6, wf_st.t_append/1e6);
}
