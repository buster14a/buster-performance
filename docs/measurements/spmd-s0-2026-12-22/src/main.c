// S0's harness. `s0 check` compares every arm with the plain loop, `s0 plant` shows that each comparison can fail, and
// `s0 time SHIFT` prints a TSV of user cycles, instructions and branch misses a call, with buffers SHIFT bytes past a multiple of
// 64. See ../README.md for the questions.
#define _GNU_SOURCE
#include "arms.h"
#include <linux/perf_event.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>

// ---------------------------------------------------------------- numbers, memory, counters

static uint64_t rng_state;

static uint64_t rng(void)
{
    uint64_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    rng_state = x;
    return x * UINT64_C(0x2545F4914F6CDD1D);
}

static uint32_t below(uint32_t limit)
{
    return (uint32_t)(((rng() >> 32) * limit) >> 32);
}

static float unit(void)
{
    return (float)(rng() >> 40) * 0x1p-24f;
}

static void die(const char* what)
{
    fprintf(stderr, "s0: %s\n", what);
    exit(1);
}

static size_t shift_bytes;

static bool timing;

// For a check: BYTES of memory right before a page that can't be touched, its first byte at a multiple of 64 when BYTES is one.
// With SHIFT, it starts SHIFT bytes past a multiple of 64 and ends 64 - SHIFT bytes before that page.
// For timing: BYTES that start SHIFT bytes past a multiple of 64, well inside a page and at another place in it than the buffers
// before, so that no loop's first vector always crosses a page and no two buffers' addresses agree in their low 12 bits.
static void* pages(size_t bytes)
{
    static uint32_t made;
    const size_t size = (bytes + 64u + 4095u) & ~(size_t)4095u;
    char* const p = mmap(NULL, size + 4096u, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED || (!timing && mprotect(p + size, 4096u, PROT_NONE) != 0))
    {
        die("no memory");
    }
    memset(p, 0, timing ? size + 4096u : size);
    const size_t inside = 64u * (1u + 3u * (made % 6u)) + shift_bytes;
    made += 1;
    return timing ? p + inside : p + size - bytes - (shift_bytes != 0 ? 64u - shift_bytes : 0u);
}

typedef struct Count Count;
struct Count
{
    uint64_t cycles;
    uint64_t instructions;
    uint64_t misses;
};

static int counters = -1;

static int counter(uint64_t config, int group)
{
    struct perf_event_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.type = PERF_TYPE_HARDWARE;
    attr.size = sizeof(attr);
    attr.config = config;
    attr.exclude_kernel = 1;
    attr.exclude_hv = 1;
    attr.read_format = PERF_FORMAT_GROUP;
    return (int)syscall(SYS_perf_event_open, &attr, 0, -1, group, 0);
}

static Count count_now(void)
{
    uint64_t v[4] = { 0 };
    Count c = { __rdtsc(), 0, 0 };
    if (counters >= 0)
    {
        if (read(counters, v, sizeof(v)) != (ssize_t)sizeof(v))
        {
            die("the counters can't be read");
        }
        c = (Count){ v[1], v[2], v[3] };
    }
    return c;
}

static int compare_double(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return (x > y) - (x < y);
}

static double median(double* v, size_t n)
{
    qsort(v, n, sizeof(v[0]), compare_double);
    return v[n / 2];
}

// ---------------------------------------------------------------- inputs

enum
{
    N_MAX = 4096,       // elements of the sweeps' arrays
    N_SWEEP = 256,
    INNER = 64,         // rows that a matrix row's sums run over in the sweeps
    N_ROW = N_MAX + 80, // a row's length in memory: 5 lines past a multiple of 4 KB, so that rows don't share a set of the cache
    WINDOWS = 8,        // the parts of the buffers that calls take in turn, so that a call doesn't read what the last one wrote
    WINDOW = 320,
};

typedef struct Data Data;
struct Data
{
    float* x;
    float* y;
    float* f_out;
    uint8_t* a;
    uint8_t* b;
    uint8_t* u_out;
    uint8_t* table;
    int32_t* i_in;
    int32_t* i_out;
    double* d_in;
    double* d_out;
    double d_c[4];
    float* row_a;
    float* row_b;
    float* cx;
    float* cy;
    uint32_t* e_out;
};
static Data d;

enum
{
    // Every 16th row of an image of 768 by 512: neighbours in a row are as alike as in the whole image.
    W_IMAGE = 768,
    H_IMAGE = 32,
    N_IMAGE = W_IMAGE * H_IMAGE,
    N_LOOK = 16384,
};

static void image(float* cx, float* cy, float x0, float x1, float y0, float y1)
{
    for (uint32_t j = 0; j < H_IMAGE; j += 1)
    {
        for (uint32_t i = 0; i < W_IMAGE; i += 1)
        {
            cx[j * W_IMAGE + i] = x0 + (float)i * ((x1 - x0) / W_IMAGE);
            cy[j * W_IMAGE + i] = y0 + (float)j * ((y1 - y0) / H_IMAGE);
        }
    }
}

static void make_data(void)
{
    rng_state = UINT64_C(0x9E3779B97F4A7C15);
    d.x = pages(N_MAX * 4);
    d.y = pages(N_MAX * 4);
    d.f_out = pages(N_MAX * 4);
    d.a = pages(N_MAX);
    d.b = pages(N_MAX);
    d.u_out = pages(N_MAX);
    d.table = pages(256);
    d.i_in = pages(N_MAX * 4);
    d.i_out = pages(N_MAX * 4);
    d.d_in = pages(N_MAX * 8);
    d.d_out = pages(N_MAX * 8);
    d.row_a = pages(INNER * 4);
    d.row_b = pages((size_t)INNER * N_ROW * 4);
    d.cx = pages(N_IMAGE * 4);
    d.cy = pages(N_IMAGE * 4);
    d.e_out = pages(N_IMAGE * 4);
    for (uint32_t i = 0; i < N_MAX; i += 1)
    {
        d.x[i] = unit() - 0.5f;
        d.y[i] = unit() - 0.5f;
        d.a[i] = (uint8_t)rng();
        d.b[i] = (uint8_t)rng();
        d.i_in[i] = (int32_t)rng();
        d.d_in[i] = unit() * 2.0 - 1.0;
    }
    for (uint32_t i = 0; i < 256; i += 1)
    {
        d.table[i] = (uint8_t)rng();
    }
    for (uint32_t i = 0; i < 4; i += 1)
    {
        d.d_c[i] = unit() - 0.5;
    }
    for (uint32_t i = 0; i < INNER; i += 1)
    {
        d.row_a[i] = unit() - 0.5f;
    }
    for (uint32_t i = 0; i < INNER * N_ROW; i += 1)
    {
        d.row_b[i] = unit() - 0.5f;
    }
    image(d.cx, d.cy, -2.0f, 1.0f, -1.0f, 1.0f);
}

// ---------------------------------------------------------------- the kernels that are timed over every length

enum Kind
{
    AXPY,
    DOT,
    DOT2,
    SUM,
    BLEND,
    CLASSIFY,
    ROW,
    PIXELS,
    CLAMP,
    POLY,
    KEEP,
    KINDS,
};
static const char* const kind_names[KINDS] = { "axpy", "dot", "dot2", "sum", "blend", "classify", "row", "pixels", "clamp", "poly", "keep" };

typedef struct Arm Arm;
struct Arm
{
    uint32_t kind;
    const char* name;
    Any* fn;
    uint32_t lanes; // of the tree a float sum is made by, 0 for the serial order
    bool narrow;    // the elements after the last whole gang are summed in the first 16 lanes
};
#define ARM(kind, fn) { kind, #fn, (Any*)fn, 0, false }
#define TREE(kind, fn, lanes, narrow) { kind, #fn, (Any*)fn, lanes, narrow }
#define ALL(kind, k) \
    ARM(kind, serial_##k), ARM(kind, plain_##k), ARM(kind, k##_mc_16), ARM(kind, k##_fm_16), ARM(kind, k##_sr_16), ARM(kind, k##_mc_32), \
    ARM(kind, k##_nt_32), ARM(kind, k##_sk_32), ARM(kind, k##_mc_64), ARM(kind, k##_nt_64), ARM(kind, k##_sk_64)
#define SUMS(kind, k) \
    ARM(kind, serial_##k), ARM(kind, plain_##k), TREE(kind, k##_mc_16, 16, false), TREE(kind, k##_fm_16, 16, false), \
    TREE(kind, k##_sr_16, 16, false), TREE(kind, k##_mc_32, 32, false), TREE(kind, k##_nt_32, 32, true), TREE(kind, k##_sk_32, 32, false), \
    TREE(kind, k##_mc_64, 64, false), TREE(kind, k##_nt_64, 64, true), TREE(kind, k##_sk_64, 64, false)
static const Arm arms[] = {
    ALL(AXPY, axpy),
    ARM(AXPY, ispc_axpy_16),
    ARM(AXPY, ispc_axpy_32),
    ARM(AXPY, ispc_axpy_64),
    SUMS(DOT, dot),
    SUMS(DOT2, dot2),
    ALL(SUM, sum),
    ARM(SUM, sum_bytes),
    ALL(BLEND, blend),
    ARM(BLEND, blend_bytes),
    ARM(CLASSIFY, serial_classify),
    ARM(CLASSIFY, plain_classify),
    ARM(CLASSIFY, classify_mc_64),
    ARM(CLASSIFY, classify_fm_64),
    ARM(CLASSIFY, classify_sr_64),
    ARM(ROW, serial_row),
    ARM(ROW, plain_row),
    ARM(ROW, plain_row_ikj),
    ARM(ROW, row_mc_16),
    ARM(ROW, row_mc_32),
    ARM(ROW, row_mc_64),
    ARM(PIXELS, serial_escape),
    ARM(PIXELS, escape_fm_16),
    ARM(PIXELS, escape_fm_32),
    ARM(PIXELS, escape_fm_64),
    ALL(CLAMP, clamp),
    ARM(POLY, serial_poly),
    ARM(POLY, plain_poly),
    ARM(POLY, poly_mc_8),
    ARM(POLY, poly_fm_8),
    ARM(POLY, poly_sr_8),
    ARM(POLY, poly_mc_32),
    ARM(POLY, poly_nt_32),
    ARM(POLY, poly_sk_32),
    ARM(KEEP, serial_keep),
    ARM(KEEP, plain_keep),
    ARM(KEEP, keep_mc_64),
    ARM(KEEP, keep_fm_64),
    ARM(KEEP, keep_sr_64),
};
enum
{
    ARMS = sizeof(arms) / sizeof(arms[0]),
};

static volatile float sink_f;
static volatile uint32_t sink_u;

#define PIXEL_FIRST (12 * W_IMAGE + 128) // a part of a row of the image that crosses the set, for the lengths of PIXELS

// COUNT calls of an arm, of N elements each or, with LIST, of the lengths there.
#define CALLS(expression) \
    for (size_t q = 0; q < count; q += 1) \
    { \
        const size_t m = list != NULL ? list[q] : n; \
        const size_t w = m <= N_SWEEP ? q % WINDOWS * WINDOW : 0; \
        expression; \
    } \
    break

static void call(const Arm* arm, size_t n, const uint16_t* list, size_t count)
{
    Any* const fn = arm->fn;
    float f = 0.0f;
    uint32_t u = 0;
    switch ((enum Kind)arm->kind)
    {
        case AXPY:
            if (strncmp(arm->name, "ispc", 4) == 0)
            {
                CALLS(((IspcAxpyFn*)fn)(d.y + w, d.x + w, 1e-7f, (int32_t)m));
            }
            CALLS(((AxpyFn*)fn)(d.y + w, d.x + w, 1e-7f, m));
        case DOT:
        case DOT2: CALLS(f += ((DotFn*)fn)(0.25f, d.x + w, d.y + w, m));
        case SUM: CALLS(u += ((SumFn*)fn)(7u, d.a + w, m));
        case BLEND: CALLS(((BlendFn*)fn)(d.u_out + w, d.a + w, d.b + w, 77u, m));
        case CLASSIFY: CALLS(((ClassifyFn*)fn)(d.u_out + w, d.a + w, d.table, m));
        case ROW: CALLS(((RowFn*)fn)(d.f_out + w, d.row_a, d.row_b + w, N_ROW, INNER, m));
        case PIXELS: CALLS(((EscapeFn*)fn)(d.cx + PIXEL_FIRST + w, d.cy + PIXEL_FIRST + w, d.e_out + w, m));
        case CLAMP: CALLS(((ClampFn*)fn)(d.i_out + w, d.i_in + w, -1000000000, 900000000, m));
        case POLY: CALLS(((PolyFn*)fn)(d.d_out + w, d.d_in + w, d.d_c, m));
        case KEEP: CALLS(((KeepFn*)fn)(d.u_out + w, d.a + w, d.b + w, 99u, m));
        case KINDS: break;
    }
    sink_f = f;
    sink_u = u;
}

// ---------------------------------------------------------------- checks

static uint32_t failures;
static bool planted;
static uint32_t planted_seen;

// Whether GOT has WANT's bytes, and nothing past them was written: the caller fills both alike. With a planted difference,
// a bit of GOT is turned first and the comparison has to see it.
static void same(const char* what, size_t n, const void* want, void* got, size_t bytes)
{
    if (planted && bytes != 0)
    {
        ((uint8_t*)got)[rng() % bytes] ^= (uint8_t)(1u << (rng() & 7u));
        if (memcmp(want, got, bytes) != 0)
        {
            planted_seen += 1;
        }
        else
        {
            failures += 1;
            printf("NOT SEEN: %s n %zu\n", what, n);
        }
    }
    else if (memcmp(want, got, bytes) != 0)
    {
        failures += 1;
        if (failures < 40)
        {
            printf("DIFFERENT: %s n %zu\n", what, n);
        }
    }
}

// The sum of products as the tree for LANES says: a sum for each lane from -0.0, then halves on halves, then the first value.
static float tree_dot(uint32_t lanes, bool narrow, bool fused, float s, const float* x, const float* y, size_t n)
{
    float lane[64];
    const size_t whole = n - n % lanes;
    for (uint32_t r = 0; r < lanes; r += 1)
    {
        lane[r] = -0.0f;
    }
    for (size_t i = 0; i < n; i += 1)
    {
        const uint32_t r = i >= whole && narrow ? (uint32_t)(i % 16) : (uint32_t)(i % lanes);
        const volatile float p = x[i] * y[i];
        lane[r] = fused ? __builtin_fmaf(x[i], y[i], lane[r]) : lane[r] + p;
    }
    for (uint32_t half = lanes / 2; half != 0; half /= 2)
    {
        for (uint32_t r = 0; r < half; r += 1)
        {
            lane[r] += lane[r + half];
        }
    }
    return s + lane[0];
}

typedef union Out Out;
union Out
{
    uint8_t u8[N_MAX * 8 + 64];
    float f32[N_MAX * 2];
};

// Both buffers hold the same noise first, so that a byte written past the end shows. The inputs end at a page that can't be read.
static void check_lengths(void)
{
    static Out want;
    static Out got;
    float* const x = d.x;
    for (uint32_t k = 0; k < ARMS; k += 1)
    {
        const Arm* const arm = &arms[k];
        Any* const fn = arm->fn;
        for (size_t n = 0; n <= 300; n += 1)
        {
            // The last N elements of each input array.
            const float* const fx = x + (N_MAX - n);
            const float* const fy = d.y + (N_MAX - n);
            const uint8_t* const a = d.a + (N_MAX - n);
            const uint8_t* const b = d.b + (N_MAX - n);
            size_t bytes = 0;
            for (size_t q = 0; q < sizeof(want); q += 1)
            {
                want.u8[q] = (uint8_t)(q * 37u + 11u);
            }
            memcpy(&got, &want, sizeof(want));
            switch ((enum Kind)arm->kind)
            {
                case AXPY:
                    bytes = (n + 32) * 4;
                    for (size_t q = 0; q < n + 32; q += 1)
                    {
                        want.f32[q] = got.f32[q] = d.y[q];
                    }
                    serial_axpy(want.f32, fx, 1.7f, n);
                    if (strncmp(arm->name, "ispc", 4) == 0)
                    {
                        ((IspcAxpyFn*)fn)(got.f32, fx, 1.7f, (int32_t)n);
                    }
                    else
                    {
                        ((AxpyFn*)fn)(got.f32, fx, 1.7f, n);
                    }
                    break;
                case DOT:
                case DOT2:
                {
                    const bool fused = arm->kind == DOT;
                    DotFn* const serial = fused ? serial_dot : serial_dot2;
                    // The serial rest adds to the total, not to a lane.
                    const size_t part = strstr(arm->name, "_sr_") != NULL ? n - n % arm->lanes : n;
                    float w = arm->lanes == 0 ? serial(0.25f, fx, fy, n) : tree_dot(arm->lanes, arm->narrow, fused, 0.25f, fx, fy, part);
                    w = arm->lanes != 0 && part != n ? serial(w, fx + part, fy + part, n - part) : w;
                    want.f32[0] = w;
                    got.f32[0] = ((DotFn*)fn)(0.25f, fx, fy, n);
                    bytes = 4;
                    break;
                }
                case SUM:
                {
                    const uint32_t w = serial_sum(7u, a, n);
                    const uint32_t g = ((SumFn*)fn)(7u, a, n);
                    memcpy(&want, &w, 4);
                    memcpy(&got, &g, 4);
                    bytes = 4;
                    break;
                }
                case BLEND:
                    serial_blend(want.u8, a, b, 77u, n);
                    ((BlendFn*)fn)(got.u8, a, b, 77u, n);
                    bytes = n + 128;
                    break;
                case CLASSIFY:
                    serial_classify(want.u8, a, d.table, n);
                    ((ClassifyFn*)fn)(got.u8, a, d.table, n);
                    bytes = n + 128;
                    break;
                case ROW:
                    serial_row(want.f32, d.row_a, d.row_b + (N_ROW - n), N_ROW, INNER, n);
                    ((RowFn*)fn)(got.f32, d.row_a, d.row_b + (N_ROW - n), N_ROW, INNER, n);
                    bytes = (n + 32) * 4;
                    break;
                case PIXELS:
                    serial_escape(d.cx + (N_IMAGE - n), d.cy + (N_IMAGE - n), (uint32_t*)want.u8, n);
                    ((EscapeFn*)fn)(d.cx + (N_IMAGE - n), d.cy + (N_IMAGE - n), (uint32_t*)got.u8, n);
                    bytes = (n + 32) * 4;
                    break;
                case CLAMP:
                    serial_clamp((int32_t*)want.u8, d.i_in + (N_MAX - n), -1000000000, 900000000, n);
                    ((ClampFn*)fn)((int32_t*)got.u8, d.i_in + (N_MAX - n), -1000000000, 900000000, n);
                    bytes = (n + 32) * 4;
                    break;
                case POLY:
                    serial_poly((double*)want.u8, d.d_in + (N_MAX - n), d.d_c, n);
                    ((PolyFn*)fn)((double*)got.u8, d.d_in + (N_MAX - n), d.d_c, n);
                    bytes = (n + 32) * 8;
                    break;
                case KEEP:
                    serial_keep(want.u8, a, b, 99u, n);
                    ((KeepFn*)fn)(got.u8, a, b, 99u, n);
                    bytes = n + 128;
                    break;
                case KINDS: break;
            }
            same(arm->name, n, &want, &got, bytes);
        }
    }
}

// ---------------------------------------------------------------- loops of a different length in each lane

typedef struct Uneven Uneven;
struct Uneven
{
    const char* name;
    Any* escape;
    Any* gcd;
    Any* lookup;
};
#define UNEVEN_(form, lanes) { #form "_" #lanes, (Any*)escape_##form##_##lanes, (Any*)gcd_##form##_##lanes, (Any*)lookup_##form##_##lanes },
static const Uneven uneven[] = {
    { "serial", (Any*)serial_escape, (Any*)serial_gcd, (Any*)serial_lookup },
    { "plain", (Any*)plain_escape, (Any*)plain_gcd, (Any*)plain_lookup },
    EACH_UNEVEN(UNEVEN_)
};
enum
{
    UNEVENS = sizeof(uneven) / sizeof(uneven[0]),
};

typedef struct Input Input;
struct Input
{
    const char* kernel;
    const char* name;
    char seed; // A tunes, B is held out, - has no random numbers
    size_t n;
    const void* p;
    const void* q;
    Chains chains;
};
static Input inputs[32];
static uint32_t input_count;

static void add_input(Input in)
{
    inputs[input_count] = in;
    input_count += 1;
}

// Keys in a table of 2,048 nodes with 2,048 / LOAD buckets, each looked up at random. EQUAL: each bucket has LOAD keys, and
// every lookup finds the last.
static void add_lookup(const char* name, char seed, uint32_t load, bool equal)
{
    enum
    {
        NODES = 2048,
    };
    const uint32_t buckets = NODES / load;
    const uint32_t shift = 32u - (uint32_t)__builtin_ctz(buckets);
    uint32_t* const head = pages(buckets * 4);
    uint32_t* const key = pages(NODES * 4);
    uint32_t* const next = pages(NODES * 4);
    uint32_t* const keys = pages(N_LOOK * 4);
    uint32_t* const depth = calloc(buckets, 4);
    uint32_t* const last = calloc(buckets, 4);
    memset(head, 0xFF, buckets * 4);
    uint32_t* const order = calloc(NODES, 4);
    for (uint32_t i = 0; i < NODES; i += 1)
    {
        const uint32_t j = below(i + 1);
        order[i] = order[j];
        order[j] = i;
    }
    for (uint32_t i = 0; i < NODES;)
    {
        const uint32_t k = (uint32_t)rng();
        const uint32_t h = buckets == 1 ? 0 : s0_hash(k, shift);
        if (equal && depth[h] == load)
        {
            continue;
        }
        const uint32_t node = order[i];
        depth[h] += 1;
        last[h] = depth[h] == 1 ? k : last[h];
        key[node] = k;
        next[node] = head[h];
        head[h] = node;
        i += 1;
    }
    for (uint32_t i = 0; i < N_LOOK; i += 1)
    {
        keys[i] = equal ? last[below(buckets)] : key[below(NODES)];
    }
    free(depth);
    free(last);
    free(order);
    add_input((Input){ "lookup", name, seed, N_LOOK, keys, NULL, { head, key, next, shift } });
}

static void add_view(const char* name, float x0, float x1, float y0, float y1)
{
    float* const cx = pages(N_IMAGE * 4);
    float* const cy = pages(N_IMAGE * 4);
    image(cx, cy, x0, x1, y0, y1);
    add_input((Input){ "escape", name, '-', N_IMAGE, cx, cy, { 0 } });
}

static void make_inputs(void)
{
    static const uint64_t seeds[2] = { UINT64_C(0xA5A5F00DCAFE1234), UINT64_C(0x0BADC0DE5EED7777) };
    for (uint32_t s = 0; s < 2; s += 1)
    {
        const char seed = s == 0 ? 'A' : 'B';
        rng_state = seeds[s];
        float* const cx = pages(N_LOOK * 4);
        float* const cy = pages(N_LOOK * 4);
        uint32_t* const a = pages(N_LOOK * 4);
        uint32_t* const b = pages(N_LOOK * 4);
        for (uint32_t i = 0; i < N_LOOK; i += 1)
        {
            cx[i] = unit() * 3.0f - 2.0f;
            cy[i] = unit() * 2.0f - 1.0f;
            a[i] = (uint32_t)rng() | 1u;
            b[i] = (uint32_t)rng() | 1u;
        }
        add_input((Input){ "escape", "random-points", seed, N_LOOK, cx, cy, { 0 } });
        add_input((Input){ "gcd", "random-pairs", seed, N_LOOK, a, b, { 0 } });
        add_lookup("random-hits-1", seed, 1, false);
        add_lookup("random-hits-4", seed, 4, false);
        add_lookup("equal-chains-4", seed, 4, true);
    }
    add_view("whole-set", -2.0f, 1.0f, -1.0f, 1.0f);
    add_view("boundary", -0.80f, -0.70f, 0.05f, 0.15f);
    add_view("inside", -0.3f, 0.1f, -0.2f, 0.2f);
    uint32_t* const a = pages(N_LOOK * 4);
    uint32_t* const b = pages(N_LOOK * 4);
    for (uint32_t i = 0; i < N_LOOK; i += 1)
    {
        a[i] = 121393u * 7u; // two neighbours of Fibonacci's: 24 steps
        b[i] = 75025u * 7u;
    }
    add_input((Input){ "gcd", "equal-pairs", '-', N_LOOK, a, b, { 0 } });
}

static void run_uneven(const Uneven* arm, const Input* in, uint32_t* out)
{
    if (in->kernel[0] == 'e')
    {
        ((EscapeFn*)arm->escape)(in->p, in->q, out, in->n);
    }
    else if (in->kernel[0] == 'g')
    {
        ((GcdFn*)arm->gcd)(in->p, in->q, out, in->n);
    }
    else
    {
        ((LookupFn*)arm->lookup)(&in->chains, in->p, out, in->n);
    }
}

// The share of 16, 32 and 64 lanes that a masked loop keeps busy, by the plain loop's own counts.
static void busy(const Input* in, double share[3], double* steps)
{
    uint32_t* const s = calloc(in->n, 4);
    for (size_t i = 0; i < in->n; i += 1)
    {
        uint32_t t = 0;
        if (in->kernel[0] == 'e')
        {
            uint32_t e;
            serial_escape((const float*)in->p + i, (const float*)in->q + i, &e, 1);
            t = e < S0_LIMIT ? e + 1 : S0_LIMIT;
        }
        else if (in->kernel[0] == 'g')
        {
            uint32_t a = ((const uint32_t*)in->p)[i];
            uint32_t b = ((const uint32_t*)in->q)[i];
            for (; b != 0; t += 1)
            {
                const uint32_t r = a % b;
                a = b;
                b = r;
            }
        }
        else
        {
            const uint32_t k = ((const uint32_t*)in->p)[i];
            uint32_t e = in->chains.head[s0_hash(k, in->chains.shift)];
            for (t = 1; in->chains.key[e] != k; t += 1)
            {
                e = in->chains.next[e];
            }
        }
        s[i] = t;
    }
    double total = 0.0;
    for (size_t i = 0; i < in->n; i += 1)
    {
        total += s[i];
    }
    *steps = total / (double)in->n;
    for (uint32_t w = 0; w < 3; w += 1)
    {
        const uint32_t lanes = 16u << w;
        double spent = 0.0;
        for (size_t i = 0; i < in->n; i += lanes)
        {
            uint32_t most = 0;
            for (size_t j = i; j < i + lanes; j += 1)
            {
                most = s[j] > most ? s[j] : most;
            }
            spent += (double)most * lanes;
        }
        share[w] = total / spent;
    }
    free(s);
}

static void check_uneven(void)
{
    uint32_t* const want = pages(N_IMAGE * 4);
    uint32_t* const got = pages(N_IMAGE * 4);
    for (uint32_t k = 0; k < input_count; k += 1)
    {
        Input in = inputs[k];
        const size_t all = in.n;
        // All of it, and lengths that leave every kind of rest.
        for (uint32_t c = 0; c < 12; c += 1)
        {
            in.n = c == 0 ? all : c < 6 ? c * 13u : 100u + c * 29u;
            memset(want, 0x5A, N_IMAGE * 4);
            run_uneven(&uneven[0], &in, want);
            for (uint32_t u = 1; u < UNEVENS; u += 1)
            {
                memset(got, 0x5A, N_IMAGE * 4);
                run_uneven(&uneven[u], &in, got);
                same(uneven[u].name, in.n, want, got, (in.n + 64 < N_IMAGE ? in.n + 64 : in.n) * 4);
            }
        }
    }
}

// ---------------------------------------------------------------- gather and scatter

typedef struct Moves Moves;
struct Moves
{
    const char* name;
    MovesFn* fn;
    MovesFn* reference; // the arm whose result it must have; itself for a reference
};
static const Moves moves[] = {
    { "ga_none", moves_ga_none, moves_ga_none }, { "gq_none", moves_gq_none, moves_gq_none }, { "ga_inst", moves_ga_inst, moves_ga_inst },
    { "ga_move", moves_ga_move, moves_ga_inst }, { "gq_inst", moves_gq_inst, moves_gq_inst }, { "gq_scan", moves_gq_scan, moves_gq_inst },
    { "gq_safe", moves_gq_safe, moves_gq_inst }, { "sa_inst", moves_sa_inst, moves_sa_inst }, { "sa_move", moves_sa_move, moves_sa_inst },
    { "sq_inst", moves_sq_inst, moves_sq_inst }, { "sq_scan", moves_sq_scan, moves_sq_inst }, { "sq_safe", moves_sq_safe, moves_sq_inst },
};
enum
{
    MOVES = sizeof(moves) / sizeof(moves[0]),
};
static const uint32_t move_sizes[3] = { 1024, 65536, 4194304 }; // words
static uint32_t* move_table;
static uint32_t move_bad;

static void make_moves(void)
{
    // 16 MB on a 2 MB boundary, and past it 2 MB that can't be touched.
    const size_t huge = (size_t)2 << 20;
    const size_t bytes = (size_t)move_sizes[2] * 4;
    char* const p = mmap(NULL, bytes + 2 * huge, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED)
    {
        die("no memory for the table");
    }
    char* const t = (char*)(((uintptr_t)p + huge - 1) & ~(huge - 1));
    (void)madvise(t, bytes, MADV_HUGEPAGE);
    move_table = (uint32_t*)t;
    for (uint32_t i = 0; i < move_sizes[2]; i += 1)
    {
        move_table[i] = i * UINT32_C(2654435761);
    }
    if (mprotect(t + bytes, 4096u * 16u, PROT_NONE) != 0)
    {
        die("mprotect");
    }
    move_bad = move_sizes[2] + 1024u;
}

static void check_moves(void)
{
    uint32_t* const kept = calloc(move_sizes[1], 4);
    for (uint32_t s = 0; s < 2; s += 1)
    {
        const uint32_t words = move_sizes[s];
        for (uint32_t k = 0; k < MOVES; k += 1)
        {
            uint32_t want = moves[k].reference(move_table, words - 1, move_bad, 3, 5000);
            memcpy(kept, move_table, words * 4);
            uint32_t got = moves[k].fn(move_table, words - 1, move_bad, 3, 5000);
            same(moves[k].name, words, &want, &got, 4);
            if (moves[k].name[0] == 's')
            {
                // The same writes again leave the same table; other writes first, then the reference's, must too.
                (void)moves[k].reference(move_table, words - 1, move_bad, 9, 5000);
                (void)moves[k].fn(move_table, words - 1, move_bad, 3, 5000);
                uint32_t* const first = calloc(words, 4);
                memcpy(first, move_table, words * 4);
                (void)moves[k].reference(move_table, words - 1, move_bad, 9, 5000);
                (void)moves[k].reference(move_table, words - 1, move_bad, 3, 5000);
                same(moves[k].name, words, move_table, first, words * 4);
                free(first);
            }
        }
    }
    free(kept);
}

// ---------------------------------------------------------------- the ceilings

enum
{
    N_FILTER = 65536,
    N_BYTES = 16384,
};
static const uint32_t matrix_sizes[2] = { 96, 480 };
static const uint32_t keep_rates[3] = { 2, 50, 98 };

typedef struct Ceiling Ceiling;
struct Ceiling
{
    char kind; // m matrix, f filter, c classify, e escape; capitals take ispc's arguments; R is a matrix by rows, H the hand's
    const char* name;
    Any* fn;
};
#define CEIL(kind, fn) { kind, #fn, (Any*)fn }
static const Ceiling ceilings[] = {
    CEIL('R', plain_row),
    CEIL('R', plain_row_ikj),
    CEIL('R', row_mc_16),
    CEIL('R', row_mc_32),
    CEIL('R', row_mc_64),
    CEIL('H', hand_matmul_f32),
    CEIL('M', ispc_matmul_ijk_16),
    CEIL('M', ispc_matmul_ijk_32),
    CEIL('M', ispc_matmul_ijk_64),
    CEIL('M', ispc_matmul_ikj_16),
    CEIL('M', ispc_matmul_ikj_32),
    CEIL('M', ispc_matmul_ikj_64),
    CEIL('M', ispc_matmul_tile_16),
    CEIL('M', ispc_matmul_tile_32),
    CEIL('M', ispc_matmul_tile_64),
    CEIL('f', plain_filter),
    CEIL('f', plain_filter_free),
    CEIL('f', filter_mc_16),
    CEIL('f', filter_mc_32),
    CEIL('f', filter_mc_64),
    CEIL('f', hand_filter),
    CEIL('F', ispc_filter_packed_16),
    CEIL('F', ispc_filter_packed_32),
    CEIL('F', ispc_filter_packed_64),
    CEIL('F', ispc_filter_scan_16),
    CEIL('F', ispc_filter_scan_32),
    CEIL('F', ispc_filter_scan_64),
    CEIL('c', plain_classify),
    CEIL('c', classify_mc_64),
    CEIL('c', hand_classify),
    CEIL('C', ispc_classify_table_16),
    CEIL('C', ispc_classify_table_32),
    CEIL('C', ispc_classify_table_64),
    CEIL('C', ispc_classify_shuffle_64),
    CEIL('e', plain_escape),
    CEIL('e', escape_fm_16),
    CEIL('e', escape_fm_32),
    CEIL('e', escape_fm_64),
    CEIL('e', hand_escape),
    CEIL('E', ispc_escape_16),
    CEIL('E', ispc_escape_32),
    CEIL('E', ispc_escape_64),
};
enum
{
    CEILINGS = sizeof(ceilings) / sizeof(ceilings[0]),
};

typedef struct Big Big;
struct Big
{
    float* a;
    float* b;
    float* c;
    uint32_t* in;
    uint32_t* out;
    uint8_t* bytes;
    uint8_t* bytes_out;
    uint32_t* counts;
};
static Big g;

static void make_big(void)
{
    const size_t n = matrix_sizes[1];
    rng_state = UINT64_C(0x1234567890ABCDEF);
    g.a = pages(n * n * 4);
    g.b = pages(n * n * 4);
    g.c = pages(n * n * 4);
    g.in = pages(N_FILTER * 4);
    g.out = pages(N_FILTER * 4 + 4);
    g.bytes = pages(N_BYTES);
    g.bytes_out = pages(N_BYTES);
    g.counts = pages(N_IMAGE * 4);
    for (size_t i = 0; i < n * n; i += 1)
    {
        g.a[i] = unit() - 0.5f;
        g.b[i] = unit() - 0.5f;
    }
    for (uint32_t i = 0; i < N_FILTER; i += 1)
    {
        g.in[i] = (uint32_t)(rng() >> 32);
    }
    for (uint32_t i = 0; i < N_BYTES; i += 1)
    {
        g.bytes[i] = (uint8_t)rng();
    }
}

static uint32_t filter_limit(uint32_t rate)
{
    return (uint32_t)(((uint64_t)rate << 32) / 100u);
}

// One run of a ceiling: SIZE is the matrix's order or the share of elements that a filter keeps. Returns a filter's count.
static size_t run_ceiling(const Ceiling* c, uint32_t size)
{
    size_t r = 0;
    switch (c->kind)
    {
        case 'R':
            for (size_t i = 0; i < size; i += 1)
            {
                ((RowFn*)c->fn)(g.c + i * size, g.a + i * size, g.b, size, size, size);
            }
            break;
        case 'H': ((MatmulFn*)c->fn)(size, g.a, g.b, g.c, 128u); break;
        case 'M': ((IspcMatmulFn*)c->fn)((int32_t)size, g.a, g.b, g.c); break;
        case 'f': r = ((FilterFn*)c->fn)(g.out, g.in, N_FILTER, filter_limit(size)); break;
        case 'F': r = (size_t)((IspcFilterFn*)c->fn)(g.out, g.in, N_FILTER, filter_limit(size)); break;
        case 'c': ((ClassifyFn*)c->fn)(g.bytes_out, g.bytes, d.table, N_BYTES); break;
        case 'C': ((IspcClassifyFn*)c->fn)(g.bytes_out, g.bytes, d.table, N_BYTES); break;
        case 'e': ((EscapeFn*)c->fn)(d.cx, d.cy, g.counts, N_IMAGE); break;
        case 'E': ((IspcEscapeFn*)c->fn)(d.cx, d.cy, g.counts, N_IMAGE); break;
        default: die("no such ceiling");
    }
    return r;
}

static char ceiling_group(char kind)
{
    return kind == 'R' || kind == 'H' || kind == 'M' ? 'm' : (char)(kind | 32);
}

static uint32_t ceiling_sizes(char group, const uint32_t** sizes)
{
    static const uint32_t one[1] = { 0 };
    *sizes = group == 'm' ? matrix_sizes : group == 'f' ? keep_rates : one;
    return group == 'm' ? 2 : group == 'f' ? 3 : 1;
}

static void check_ceilings(void)
{
    const size_t n = matrix_sizes[1];
    void* const want = malloc(n * n * 4);
    char last = 0;
    uint32_t last_size = 0;
    size_t kept = 0;
    for (uint32_t s = 0; s < 3; s += 1)
    {
        for (uint32_t k = 0; k < CEILINGS; k += 1)
        {
            const Ceiling* const c = &ceilings[k];
            const char group = ceiling_group(c->kind);
            const uint32_t* sizes;
            if (s >= ceiling_sizes(group, &sizes))
            {
                continue;
            }
            const uint32_t size = sizes[s];
            const size_t r = run_ceiling(c, size);
            void* const out = group == 'm' ? (void*)g.c : group == 'f' ? (void*)g.out : group == 'c' ? (void*)g.bytes_out : (void*)g.counts;
            size_t bytes = group == 'm' ? (size_t)size * size * 4 : group == 'f' ? r * 4 : group == 'c' ? (size_t)N_BYTES : (size_t)N_IMAGE * 4;
            if (group != last || size != last_size)
            {
                memcpy(want, out, bytes);
                kept = r;
                last = group;
                last_size = size;
            }
            if (r != kept)
            {
                failures += 1;
                printf("DIFFERENT: %s keeps %zu, not %zu\n", c->name, r, kept);
            }
            if (c->kind == 'E' && !planted)
            {
                // ispc may fuse across statements, so a few points at the border end an iteration apart.
                uint32_t apart = 0;
                for (uint32_t i = 0; i < N_IMAGE; i += 1)
                {
                    apart += ((const uint32_t*)want)[i] != g.counts[i];
                }
                printf("%s: %u of %u points have another count\n", c->name, apart, (uint32_t)N_IMAGE);
                failures += apart > N_IMAGE / 100 ? 1 : 0;
            }
            else
            {
                same(c->name, size, want, out, bytes);
            }
        }
    }
    free(want);
}

// ---------------------------------------------------------------- timing

enum
{
    ROUNDS = 9,
    GOAL = 40000, // cycles of a sample over one length
};

typedef struct Sample Sample;
struct Sample
{
    double cycles[ROUNDS];
    double instructions[ROUNDS];
    double misses[ROUNDS];
};

static void put(Sample* s, uint32_t round, Count from, Count to, double calls)
{
    s->cycles[round] = (double)(to.cycles - from.cycles) / calls;
    s->instructions[round] = (double)(to.instructions - from.instructions) / calls;
    s->misses[round] = (double)(to.misses - from.misses) / calls;
}

static void row(const char* question, const char* kernel, const char* input, const char* arm, size_t n, Sample* s)
{
    const double c = median(s->cycles, ROUNDS);
    const double i = median(s->instructions, ROUNDS);
    const double m = median(s->misses, ROUNDS);
    printf("%s\t%s\t%s\t%s\t%zu\t%.6g\t%.6g\t%.4g\n", question, kernel, input, arm, n, c, i, m);
}

static void shuffle(uint32_t* order, uint32_t n)
{
    for (uint32_t i = 0; i < n; i += 1)
    {
        const uint32_t j = below(i + 1);
        order[i] = order[j];
        order[j] = i;
    }
}

static void time_lengths(void)
{
    static Sample s[ARMS];
    static uint32_t lengths[N_SWEEP + 2];
    enum
    {
        MIXED = 8192,
    };
    static uint16_t mixed[ROUNDS][MIXED];
    uint32_t order[ARMS];
    shuffle(lengths, N_SWEEP + 1);
    lengths[N_SWEEP + 1] = N_MAX;
    for (uint32_t q = 0; q < N_SWEEP + 2; q += 1)
    {
        const size_t n = lengths[q];
        uint32_t calls[ARMS];
        for (uint32_t k = 0; k < ARMS; k += 1)
        {
            // Two calls to load what it needs, eight to see what it costs.
            call(&arms[k], n, NULL, WINDOWS);
            const Count from = count_now();
            call(&arms[k], n, NULL, 8);
            const Count to = count_now();
            const uint64_t each = (to.cycles - from.cycles) / 8u + 1u;
            const uint64_t want = GOAL / each;
            calls[k] = want < WINDOWS ? WINDOWS : want > 4096 ? 4096 : (uint32_t)want / WINDOWS * WINDOWS;
        }
        for (uint32_t round = 0; round < ROUNDS; round += 1)
        {
            shuffle(order, ARMS);
            for (uint32_t o = 0; o < ARMS; o += 1)
            {
                const uint32_t k = order[o];
                call(&arms[k], n, NULL, calls[k] / 8u + WINDOWS);
                const Count from = count_now();
                call(&arms[k], n, NULL, calls[k]);
                put(&s[k], round, from, count_now(), calls[k]);
            }
        }
        for (uint32_t k = 0; k < ARMS; k += 1)
        {
            row("length", kind_names[arms[k].kind], "fixed", arms[k].name, n, &s[k]);
        }
    }
    // Every length from 1 to 256 as often as any other, in an order that doesn't repeat.
    for (uint32_t round = 0; round < ROUNDS; round += 1)
    {
        for (uint32_t p = 0; p < MIXED; p += N_SWEEP)
        {
            uint32_t one[N_SWEEP];
            shuffle(one, N_SWEEP);
            for (uint32_t i = 0; i < N_SWEEP; i += 1)
            {
                mixed[round][p + i] = (uint16_t)(one[i] + 1u);
            }
        }
        shuffle(order, ARMS);
        for (uint32_t o = 0; o < ARMS; o += 1)
        {
            const uint32_t k = order[o];
            const size_t calls = arms[k].kind == PIXELS || arms[k].kind == ROW ? MIXED / 8 : MIXED;
            call(&arms[k], 0, mixed[round], 64);
            const Count from = count_now();
            call(&arms[k], 0, mixed[round], calls);
            put(&s[k], round, from, count_now(), (double)calls);
        }
    }
    for (uint32_t k = 0; k < ARMS; k += 1)
    {
        row("length", kind_names[arms[k].kind], "mixed", arms[k].name, 0, &s[k]);
    }
}

static void time_uneven(void)
{
    static Sample s[UNEVENS];
    uint32_t order[UNEVENS];
    uint32_t* const out = pages(N_IMAGE * 4);
    for (uint32_t k = 0; k < input_count; k += 1)
    {
        const Input* const in = &inputs[k];
        char name[64];
        snprintf(name, sizeof(name), "%s:%c", in->name, in->seed);
        double share[3];
        double steps;
        busy(in, share, &steps);
        printf("busy\t%s\t%s\t%.4f\t%zu\t%.4f\t%.4f\t%.4f\n", in->kernel, name, steps, in->n, share[0], share[1], share[2]);
        for (uint32_t round = 0; round < ROUNDS; round += 1)
        {
            shuffle(order, UNEVENS);
            for (uint32_t o = 0; o < UNEVENS; o += 1)
            {
                const uint32_t u = order[o];
                Input part = *in;
                part.n = in->n / 8;
                run_uneven(&uneven[u], &part, out);
                const Count from = count_now();
                run_uneven(&uneven[u], in, out);
                put(&s[u], round, from, count_now(), (double)in->n);
            }
        }
        for (uint32_t u = 0; u < UNEVENS; u += 1)
        {
            row("refill", in->kernel, name, uneven[u].name, in->n, &s[u]);
        }
    }
}

static void time_moves(void)
{
    static Sample s[MOVES];
    uint32_t order[MOVES];
    static const char* const names[3] = { "4KB", "256KB", "16MB" };
    static const size_t counts[3] = { 16384, 16384, 8192 };
    for (uint32_t z = 0; z < 3; z += 1)
    {
        for (uint32_t round = 0; round < ROUNDS; round += 1)
        {
            shuffle(order, MOVES);
            for (uint32_t o = 0; o < MOVES; o += 1)
            {
                const uint32_t k = order[o];
                sink_u = moves[k].fn(move_table, move_sizes[z] - 1, move_bad, 1000u + round, z == 2 ? 65536 : 2048);
                const Count from = count_now();
                sink_u = moves[k].fn(move_table, move_sizes[z] - 1, move_bad, 50u + round, counts[z]);
                put(&s[k], round, from, count_now(), (double)counts[z]);
            }
        }
        for (uint32_t k = 0; k < MOVES; k += 1)
        {
            row("moves", moves[k].name[0] == 'g' ? "gather" : "scatter", names[z], moves[k].name, counts[z], &s[k]);
        }
    }
}

static void time_ceilings(void)
{
    static Sample s[CEILINGS];
    static const char* const names[4] = { "matrix", "filter", "classify", "escape" };
    for (uint32_t z = 0; z < 3; z += 1)
    {
        for (uint32_t round = 0; round < ROUNDS; round += 1)
        {
            uint32_t order[CEILINGS];
            shuffle(order, CEILINGS);
            for (uint32_t o = 0; o < CEILINGS; o += 1)
            {
                const Ceiling* const c = &ceilings[order[o]];
                const uint32_t* sizes;
                if (z < ceiling_sizes(ceiling_group(c->kind), &sizes))
                {
                    const bool big = sizes[z] == matrix_sizes[1];
                    const uint32_t repeat = big ? 1 : 3;
                    sink_u = (uint32_t)(big ? 0 : run_ceiling(c, sizes[z]));
                    const Count from = count_now();
                    for (uint32_t r = 0; r < repeat; r += 1)
                    {
                        sink_u = (uint32_t)run_ceiling(c, sizes[z]);
                    }
                    put(&s[order[o]], round, from, count_now(), repeat);
                }
            }
        }
        for (uint32_t k = 0; k < CEILINGS; k += 1)
        {
            const char group = ceiling_group(ceilings[k].kind);
            const uint32_t* sizes;
            if (z < ceiling_sizes(group, &sizes))
            {
                char input[16];
                snprintf(input, sizeof(input), "%u", sizes[z]);
                row("ceiling", names[group == 'm' ? 0 : group == 'f' ? 1 : group == 'c' ? 2 : 3], input, ceilings[k].name, sizes[z], &s[k]);
            }
        }
    }
}

// Added after the runs of S0. See extra.c.
static const Ceiling extras[] = {
    CEIL('f', filter_rs_16),
    CEIL('f', filter_cs_16),
    CEIL('f', filter_re_16),
    CEIL('f', filter_ce_16),
    CEIL('f', filter_fs_16),
    CEIL('f', filter_rs_64),
    CEIL('f', filter_cs_64),
    CEIL('f', filter_re_64),
    CEIL('f', filter_ce_64),
    CEIL('f', filter_fs_64),
    CEIL('f', hand_filter),
    CEIL('F', ispc_filter_packed_16),
    CEIL('F', ispc_filter_packed_64),
};
enum
{
    EXTRAS = sizeof(extras) / sizeof(extras[0]),
};

static size_t run_extra(const Ceiling* c, uint32_t rate, size_t n)
{
    return c->kind == 'f' ? ((FilterFn*)c->fn)(g.out, g.in, n, filter_limit(rate)) : (size_t)((IspcFilterFn*)c->fn)(g.out, g.in, (int32_t)n, filter_limit(rate));
}

static void check_extras(void)
{
    uint32_t* const want = calloc(N_FILTER, 4);
    for (uint32_t k = 0; k < EXTRAS; k += 1)
    {
        for (uint32_t z = 0; z < 3; z += 1)
        {
            for (size_t n = z == 0 ? N_FILTER : 0; n <= N_FILTER; n += n < 300 ? 1 : N_FILTER)
            {
                const size_t w = serial_filter(want, g.in, n, filter_limit(keep_rates[z]));
                const size_t r = run_extra(&extras[k], keep_rates[z], n);
                failures += w != r;
                same(extras[k].name, n, want, g.out, w * 4);
            }
        }
    }
    free(want);
}

static void time_extras(void)
{
    static Sample s[EXTRAS];
    static const size_t lengths[2] = { 4096, N_FILTER };
    for (uint32_t l = 0; l < 2; l += 1)
    {
        for (uint32_t z = 0; z < 3; z += 1)
        {
            for (uint32_t round = 0; round < ROUNDS; round += 1)
            {
                uint32_t order[EXTRAS];
                shuffle(order, EXTRAS);
                for (uint32_t o = 0; o < EXTRAS; o += 1)
                {
                    const Ceiling* const c = &extras[order[o]];
                    const uint32_t repeat = l == 0 ? 32 : 4;
                    sink_u = (uint32_t)run_extra(c, keep_rates[z], lengths[l]);
                    const Count from = count_now();
                    for (uint32_t r = 0; r < repeat; r += 1)
                    {
                        sink_u = (uint32_t)run_extra(c, keep_rates[z], lengths[l]);
                    }
                    put(&s[order[o]], round, from, count_now(), (double)repeat * (double)lengths[l] / 16.0);
                }
            }
            for (uint32_t k = 0; k < EXTRAS; k += 1)
            {
                char input[16];
                snprintf(input, sizeof(input), "%u%%", keep_rates[z]);
                row("extra", "filter", input, extras[k].name, lengths[l], &s[k]);
            }
        }
    }
}

int main(int argc, char** argv)
{
    const char* const mode = argc > 1 ? argv[1] : "check";
    shift_bytes = argc > 2 ? (size_t)atoi(argv[2]) : 0;
    planted = strcmp(mode, "plant") == 0;
    timing = strcmp(mode, "time") == 0;
    int status = 0;
    make_data();
    make_inputs();
    make_moves();
    make_big();
    if (strcmp(mode, "time") == 0)
    {
        counters = counter(PERF_COUNT_HW_CPU_CYCLES, -1);
        if (counters < 0 || counter(PERF_COUNT_HW_INSTRUCTIONS, counters) < 0 || counter(PERF_COUNT_HW_BRANCH_MISSES, counters) < 0)
        {
            fprintf(stderr, "s0: no counters here: times are in TSC ticks\n");
            counters = -1;
        }
        const char* const what = argc > 3 ? argv[3] : "all";
        const bool all = strcmp(what, "all") == 0;
        rng_state = UINT64_C(0xFEEDFACE) + (argc > 4 ? (uint64_t)atoi(argv[4]) * 1000003u : 0u);
        if (all || strcmp(what, "moves") == 0)
        {
            time_moves();
        }
        if (all || strcmp(what, "length") == 0)
        {
            time_lengths();
        }
        if (all || strcmp(what, "refill") == 0)
        {
            time_uneven();
        }
        if (all || strcmp(what, "ceiling") == 0)
        {
            time_ceilings();
        }
        if (strcmp(what, "extra") == 0)
        {
            time_extras();
        }
    }
    else
    {
        check_lengths();
        check_uneven();
        check_moves();
        check_ceilings();
        check_extras();
        printf(planted ? "%u planted differences seen, %u not\n" : "checked, %u differences\n", planted ? planted_seen : failures, failures);
        status = failures != 0;
    }
    return status;
}
