// Every kernel's prototype and the tables of arms.
#ifndef S0_ARMS_H
#define S0_ARMS_H
#include "s0.h"

typedef void Any(void);
typedef void AxpyFn(float* restrict, const float* restrict, float, size_t);
typedef float DotFn(float, const float* restrict, const float* restrict, size_t);
typedef uint32_t SumFn(uint32_t, const uint8_t* restrict, size_t);
typedef void BlendFn(uint8_t* restrict, const uint8_t* restrict, const uint8_t* restrict, uint32_t, size_t);
typedef void ClassifyFn(uint8_t* restrict, const uint8_t* restrict, const uint8_t* restrict, size_t);
typedef void EscapeFn(const float* restrict, const float* restrict, uint32_t* restrict, size_t);
typedef void GcdFn(const uint32_t* restrict, const uint32_t* restrict, uint32_t* restrict, size_t);
typedef void LookupFn(const Chains* restrict, const uint32_t* restrict, uint32_t* restrict, size_t);
typedef void RowFn(float* restrict, const float* restrict, const float* restrict, size_t, size_t, size_t);
typedef size_t FilterFn(uint32_t* restrict, const uint32_t* restrict, size_t, uint32_t);
typedef void ClampFn(int32_t* restrict, const int32_t* restrict, int32_t, int32_t, size_t);
typedef void PolyFn(double* restrict, const double* restrict, const double* restrict, size_t);
typedef void KeepFn(uint8_t* restrict, const uint8_t* restrict, const uint8_t* restrict, uint8_t, size_t);
typedef uint32_t MovesFn(uint32_t*, uint32_t, uint32_t, uint32_t, size_t);
typedef void MatmulFn(size_t, const float* restrict, const float* restrict, float* restrict, size_t);
typedef void IspcAxpyFn(float*, const float*, float, int32_t);
typedef void IspcMatmulFn(int32_t, const float*, const float*, float*);
typedef int32_t IspcFilterFn(uint32_t*, const uint32_t*, int32_t, uint32_t);
typedef void IspcClassifyFn(uint8_t*, const uint8_t*, const uint8_t*, int32_t);
typedef void IspcEscapeFn(const float*, const float*, uint32_t*, int32_t);

#define PLAIN(X) X(serial) X(plain)
#define LOOPS(p) \
    AxpyFn p##_axpy; DotFn p##_dot; DotFn p##_dot2; SumFn p##_sum; BlendFn p##_blend; ClassifyFn p##_classify; EscapeFn p##_escape; \
    GcdFn p##_gcd; LookupFn p##_lookup; RowFn p##_row; RowFn p##_row_ikj; FilterFn p##_filter; FilterFn p##_filter_free; ClampFn p##_clamp; \
    PolyFn p##_poly; KeepFn p##_keep;
PLAIN(LOOPS)
#undef LOOPS

#define FORM(f) AxpyFn axpy_##f; DotFn dot_##f; DotFn dot2_##f; SumFn sum_##f; BlendFn blend_##f; ClampFn clamp_##f;
FORM(mc_16) FORM(fm_16) FORM(sr_16) FORM(mc_32) FORM(nt_32) FORM(sk_32) FORM(mc_64) FORM(nt_64) FORM(sk_64)
#undef FORM
#define FORM(f) ClassifyFn classify_##f; KeepFn keep_##f;
FORM(mc_64) FORM(fm_64) FORM(sr_64)
#undef FORM
PolyFn poly_mc_8, poly_fm_8, poly_sr_8, poly_mc_32, poly_nt_32, poly_sk_32;
SumFn sum_bytes;
BlendFn blend_bytes;
RowFn row_mc_16, row_mc_32, row_mc_64;
FilterFn filter_mc_16, filter_mc_32, filter_mc_64;
#define EACH_LANES(X, form) X(form, 16) X(form, 32) X(form, 64)
#define EACH_UNEVEN(X) \
    EACH_LANES(X, fm) EACH_LANES(X, rq_i) EACH_LANES(X, rh_i) EACH_LANES(X, rt_i) EACH_LANES(X, rq_m) EACH_LANES(X, rh_m) EACH_LANES(X, rt_m)
#define UNEVEN(form, lanes) EscapeFn escape_##form##_##lanes; GcdFn gcd_##form##_##lanes; LookupFn lookup_##form##_##lanes;
EACH_UNEVEN(UNEVEN)
#undef UNEVEN

FilterFn hand_filter;
FilterFn filter_rs_16, filter_cs_16, filter_re_16, filter_ce_16, filter_fs_16, filter_rs_64, filter_cs_64, filter_re_64, filter_ce_64, filter_fs_64;
ClassifyFn hand_classify;
EscapeFn hand_escape;
MatmulFn hand_matmul_f32;

MovesFn moves_ga_none, moves_gq_none, moves_ga_inst, moves_ga_move, moves_gq_inst, moves_gq_scan, moves_gq_safe;
MovesFn moves_sa_inst, moves_sa_move, moves_sq_inst, moves_sq_scan, moves_sq_safe;

#define ISPC(w) \
    IspcAxpyFn ispc_axpy_##w; IspcMatmulFn ispc_matmul_ijk_##w, ispc_matmul_ikj_##w, ispc_matmul_tile_##w; IspcFilterFn ispc_filter_packed_##w, ispc_filter_scan_##w; \
    IspcClassifyFn ispc_classify_table_##w; IspcEscapeFn ispc_escape_##w;
ISPC(16) ISPC(32) ISPC(64)
#undef ISPC
IspcClassifyFn ispc_classify_shuffle_64;
#endif
