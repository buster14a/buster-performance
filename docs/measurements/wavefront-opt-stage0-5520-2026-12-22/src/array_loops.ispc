// The 28-loop suite's vectorizable loops as an ISPC programmer writes them. Strict floating point: no reductions on floats here.
struct WfBenchParticle { int32 x; int32 y; int32 w; int32 pad; };
#define N ((uniform int32)n)
export uniform int64 k_sum_i32(const uniform int32 a[], uniform uint64 n) { varying int64 s = 0; foreach (i = 0 ... N) { s += a[i]; } return reduce_add(s); }
export uniform uint32 k_sum_u8(const uniform uint8 a[], uniform uint64 n) { varying uint32 s = 0; foreach (i = 0 ... N) { s += a[i]; } return (uniform uint32)reduce_add(s); }
export uniform uint32 k_dot_i16(const uniform int16 a[], const uniform int16 b[], uniform uint64 n) { varying uint32 s = 0; foreach (i = 0 ... N) { s += (uint32)((int32)a[i] * (int32)b[i]); } return (uniform uint32)reduce_add(s); }
export uniform int32 k_max_i32(const uniform int32 a[], uniform uint64 n) { varying int32 m = -2147483647 - 1; foreach (i = 0 ... N) { m = max(m, a[i]); } return reduce_max(m); }
export uniform uint64 k_count_eq_u8(const uniform uint8 a[], uniform uint64 n, uniform uint8 v) { varying uint32 c = 0; foreach (i = 0 ... N) { if (a[i] == v) { c += 1; } } return (uniform uint64)reduce_add(c); }
export uniform int64 k_cond_sum_i32(const uniform int32 a[], uniform uint64 n, uniform int32 t) { varying int64 s = 0; foreach (i = 0 ... N) { if (a[i] > t) { s += a[i]; } } return reduce_add(s); }
export uniform uint64 k_popcount_u64(const uniform uint64 a[], uniform uint64 n) { varying uint32 s = 0; foreach (i = 0 ... N) { s += (uint32)popcnt((int64)a[i]); } return (uniform uint64)reduce_add(s); }
export uniform int64 k_aos_sum(const uniform WfBenchParticle p[], uniform uint64 n) { varying int64 s = 0; foreach (i = 0 ... N) { s += (int64)p[i].x * p[i].w; } return reduce_add(s); }
export void k_add_i32(uniform int32 d[], const uniform int32 a[], const uniform int32 b[], uniform uint64 n) { foreach (i = 0 ... N) { d[i] = (int32)((uint32)a[i] + (uint32)b[i]); } }
export void k_saxpy_f32(uniform float y[], const uniform float x[], uniform float k, uniform uint64 n) { foreach (i = 0 ... N) { y[i] += k * x[i]; } }
export void k_scale_u8(uniform uint8 d[], const uniform uint8 s[], uniform uint32 k, uniform uint64 n) { foreach (i = 0 ... N) { d[i] = (uint8)((s[i] * k) >> 8); } }
export void k_blend_u8(uniform uint8 d[], const uniform uint8 a[], const uniform uint8 b[], uniform uint32 alpha, uniform uint64 n) { foreach (i = 0 ... N) { d[i] = (uint8)((a[i] * alpha + b[i] * (256 - alpha)) >> 8); } }
export void k_clamp_i32(uniform int32 d[], const uniform int32 a[], uniform int32 lo, uniform int32 hi, uniform int32 n) { foreach (i = 0 ... n) { const int32 v = a[i]; d[i] = v < lo ? lo : v > hi ? hi : v; } }
export void k_i32_to_f32(uniform float d[], const uniform int32 a[], uniform float k, uniform uint64 n) { foreach (i = 0 ... N) { d[i] = (float)a[i] * k; } }
export void k_fill_u32(uniform uint32 d[], uniform uint32 v, uniform uint64 n) { foreach (i = 0 ... N) { d[i] = v; } }
export void k_copy_u8(uniform uint8 d[], const uniform uint8 s[], uniform uint64 n) { foreach (i = 0 ... N) { d[i] = s[i]; } }
export void k_stencil3_u8(uniform uint8 d[], const uniform uint8 s[], uniform uint64 n) { if (n >= 3) { foreach (i = 1 ... N - 1) { d[i] = (uint8)(((uint32)s[i - 1] + 2 * (uint32)s[i] + (uint32)s[i + 1] + 2) >> 2); } } }
export void k_rgb_to_gray(uniform uint8 g[], const uniform uint8 rgb[], uniform int32 n) { foreach (i = 0 ... n) { g[i] = (uint8)((77 * (uint32)rgb[3 * i] + 150 * (uint32)rgb[3 * i + 1] + 29 * (uint32)rgb[3 * i + 2]) >> 8); } }
export void k_matmul_f32(uniform float c[], const uniform float a[], const uniform float b[], uniform uint64 n)
{
    for (uniform int32 i = 0; i < N; ++i) { for (uniform int32 k = 0; k < N; ++k) { const uniform float aik = a[i * N + k]; foreach (j = 0 ... N) { c[i * N + j] += aik * b[k * N + j]; } } }
}
export void k_daxpy_f64(uniform double y[], const uniform double x[], uniform double k, uniform uint64 n) { foreach (i = 0 ... N) { y[i] += k * x[i]; } }
