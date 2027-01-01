// Reads a recording of buster-wf --record (WFR1, version 5) and reads counters with rdpmc. A counting tool for the design, not compiler code.
#pragma once
#ifndef DATA
#define DATA "/dev/shm/wf-design" // where the recordings are
#endif
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <fcntl.h>
#include <linux/perf_event.h>
#include <immintrin.h>
#include <x86intrin.h>

typedef struct { uint32_t magic, version, n_units, n_funcs, n_syms, n_structs, n_fields, n_toks, n_events, n_i64s, n_f64s, n_idents, n_types; } Hdr;
typedef struct { uint32_t unit_id, ident_id, ty, aux; int64_t val; uint8_t kind, pad[3]; uint32_t code; } Sym;
typedef struct { uint32_t unit_id, sid, size, align, first_field, field_count; uint8_t is_union, is_vector; uint16_t pad; } Struct;
typedef struct { uint32_t ident_id, byte_off, ty; uint8_t bf_pos, bf_width; uint16_t code; } Field;
typedef struct
{
    uint32_t unit_id, fn_id, ret_ty, tok_start, tok_count, ev_start, ev_count, mop_count, frame_size, i64_base, f64_base;
    uint16_t nparams, nlocals;
    uint32_t flags, param_ids[128], param_tys[128];
    uint16_t param_codes[128];
} Func;
typedef struct { uint8_t kind, len, bdepth, pdepth; uint32_t data; } Tok;
typedef struct { uint8_t b[16]; } Event;

typedef struct
{
    Hdr h;
    const Func* f;
    const Sym* s;
    const Struct* st;
    const Field* fl;
    const Tok* t;
} Wfr;

static Wfr wfr_open(const char* path)
{
    Wfr w;
    int fd = open(path, O_RDONLY);
    struct stat sb;
    if (fd < 0 || fstat(fd, &sb) != 0) { perror(path); exit(2); }
    const uint8_t* p = mmap(NULL, (size_t)sb.st_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_POPULATE, fd, 0);
    memcpy(&w.h, p, sizeof(Hdr));
    p += sizeof(Hdr);
    if (w.h.magic != 0x31524657 || w.h.version != 5) { fprintf(stderr, "bad recording\n"); exit(2); }
    w.f = (const Func*)p; p += sizeof(Func) * w.h.n_funcs;
    w.s = (const Sym*)p; p += sizeof(Sym) * w.h.n_syms;
    w.st = (const Struct*)p; p += sizeof(Struct) * w.h.n_structs;
    w.fl = (const Field*)p; p += sizeof(Field) * w.h.n_fields;
    w.t = (const Tok*)p;
    return w;
}

// Counters: instructions and branch misses of user code, by rdpmc.
static struct perf_event_mmap_page* pc_page[3];
static void pc_open(void)
{
    const uint64_t cfg[3] = { PERF_COUNT_HW_INSTRUCTIONS, PERF_COUNT_HW_BRANCH_MISSES, PERF_COUNT_HW_CPU_CYCLES };
    for (int i = 0; i < 3; i += 1)
    {
        struct perf_event_attr a = { .type = PERF_TYPE_HARDWARE, .size = sizeof(a), .config = cfg[i], .exclude_kernel = 1, .exclude_hv = 1 };
        int fd = (int)syscall(SYS_perf_event_open, &a, 0, -1, -1, 0);
        if (fd < 0) { perror("perf_event_open"); exit(2); }
        pc_page[i] = mmap(NULL, 4096, PROT_READ, MAP_SHARED, fd, 0);
    }
}
static inline __attribute__((always_inline)) uint64_t pc_read(int i)
{
    const struct perf_event_mmap_page* p = pc_page[i];
    uint32_t seq;
    uint64_t v;
    do
    {
        seq = p->lock;
        __asm__ volatile("" ::: "memory");
        const uint32_t idx = p->index;
        int64_t c = (int64_t)p->offset;
        if (idx != 0)
        {
            int64_t r = (int64_t)__rdpmc((int)idx - 1);
            r <<= 64 - p->pmc_width;
            r >>= 64 - p->pmc_width;
            c += r;
        }
        v = (uint64_t)c;
        __asm__ volatile("" ::: "memory");
    } while (p->lock != seq);
    return v;
}
typedef struct { uint64_t ins, mis, cyc; } Pc;
static Pc pc_over;
// With STEP, limits/step.c steps through the chain between the markers. Then nothing reads the counters: each step is a context switch, and the read repeats until none falls into it.
#ifdef STEP
#define STEP_CHUNK __asm__ volatile("int3; .byte 0x66, 0x66, 0x90")
#define STEP_ON __asm__ volatile("int3; .byte 0x66, 0x90")
#define STEP_OFF __asm__ volatile("int3; .byte 0x0f, 0x1f, 0x00")
#define pc_now() ((Pc){ 0 })
#else
#define STEP_CHUNK (void)0
static int pctl_ = -1, pack_ = -1; // PCTL=fifo PACK=fifo: perf record --control samples only the chain
static void pctl_say(const char* s, int n) { if (pctl_ >= 0) { char b[8]; (void)!write(pctl_, s, n); (void)!read(pack_, b, 5); } }
#define STEP_ON (getenv("PKIND") == NULL ? pctl_say("enable\n", 7) : (void)0)
#define STEP_OFF (getenv("PKIND") == NULL ? pctl_say("disable\n", 8) : (void)0)
static inline __attribute__((always_inline)) Pc pc_now(void) { _mm_lfence(); Pc r; r.mis = pc_read(1); r.ins = pc_read(0); r.cyc = pc_read(2); _mm_lfence(); return r; }
#endif
static inline void pc_add(Pc* acc, Pc a, Pc b) { acc->ins += b.ins - a.ins - pc_over.ins; acc->mis += b.mis - a.mis; acc->cyc += b.cyc - a.cyc - pc_over.cyc; }
static void pc_calibrate(void)
{
    uint64_t best = ~0ull, bc = ~0ull;
    for (int i = 0; i < 1000; i += 1) { Pc a = pc_now(), b = pc_now(); if (b.ins - a.ins < best) best = b.ins - a.ins; if (b.cyc - a.cyc < bc) bc = b.cyc - a.cyc; }
    pc_over.ins = best; pc_over.cyc = bc;
}
