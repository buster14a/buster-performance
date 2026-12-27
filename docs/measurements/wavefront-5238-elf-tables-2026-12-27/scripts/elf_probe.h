// Temporary #5238 probe, built only in the detached profiling checkout.
#pragma once
#include <linux/perf_event.h>
#include <stdint.h>
#include <stddef.h>

enum Phase
{
    P_EMPTY, P_PREP, P_TESTS, P_FOLD, P_GOT, P_TLS, P_UNNAMED, P_MEASURE, P_LAYOUT, P_COPY, P_UNWIND,
    P_SYMBOLS, P_TEXT, P_DATA, P_TDATA, P_TAIL, P_END, P_WRITE, P_DONE, P_COUNT
};

enum Buffer
{
    SRC, POOL, OFFSETS, LENGTHS, SYMBOLS, REMAP, TEXT_REL, DATA_REL, RO, DATA, TDATA,
    O_TEXT, O_RO, O_DATA, O_TDATA, O_TREL, O_DREL, O_EH, O_SYMS, O_STR, OBJECT, OTHER, BUFFERS
};

typedef struct Range
{
    uintptr_t start;
    uintptr_t size;
} Range;

typedef struct Sample
{
    uint64_t count;
    uint64_t enabled;
    uint64_t running;
    uint64_t counters[4];
    uint64_t ticks;
} Sample;

typedef struct Capture
{
    long pid;
    long mapped;
    long direct;
    uint32_t nsyms;
    uint32_t nloc;
    uint32_t omitted;
    uint32_t id_src;
    uint32_t id_pool;
    uint32_t direct_pool;
    uint32_t empty;
    uint32_t lengths[6];
    uint32_t nrel[2];
    uint32_t section[2];
    uint32_t nframe;
    uint32_t before;
    uint64_t tokens;
    Range buffers[BUFFERS];
    Sample data[P_COUNT];
} Capture;

#ifndef OFFLINE
#if BUSTER_WF_ENABLE_TRACE
#define MEASURE(phase) ((void)wf_perf_push(eng, WF_STG_ELF_WRITE + (uint32_t)(phase)))
#define PROBE_BEGIN() MEASURE(P_PREP)
#define PROBE_END() ((void)0)
#define PROBE_FINISH() ((void)0)
#else
static Capture capture;
#ifndef IBS
static int perf_leader;
#endif

__attribute__((noinline)) static void mark(enum Phase phase)
{
    Sample* s = &capture.data[phase];
#ifdef IBS
    long now[2];
    if (wf_sys_call3(SYS_clock_gettime, 1, (long)now, 0) != 0)
    {
        wf_sys_exit(81);
    }
    s->ticks = now[0] * UINT64_C(1000000000) + now[1];
#else
    if (wf_sys_read_raw(perf_leader, s, offsetof(Sample, ticks)) != offsetof(Sample, ticks) || s->count != 4u)
    {
        wf_sys_exit(81);
    }
    s->ticks = __rdtsc();
#endif
}

__attribute__((noinline)) static void probe_begin(WfEngine* eng)
{
    memset(&capture, 0, sizeof(capture));
    capture.pid = wf_sys_call3(SYS_getpid, 0, 0, 0);
    capture.before = eng->reloc_count;
#ifndef IBS
    static const uint32_t types[] = { PERF_TYPE_HARDWARE, PERF_TYPE_HARDWARE, PERF_TYPE_HW_CACHE, PERF_TYPE_RAW };
    static const uint64_t config[] = {
        PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_INSTRUCTIONS,
        PERF_COUNT_HW_CACHE_L1D | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16),
        UINT64_C(0x100001ea0)
    };
    perf_leader = -1;
    for (uint32_t i = 0u; i < 4u; i += 1u)
    {
        struct perf_event_attr a = {
            .type = types[i], .size = sizeof(a), .config = config[i],
            .read_format = PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING,
            .exclude_kernel = 1u, .exclude_hv = 1u,
        };
        const long fd = wf_sys_call6(SYS_perf_event_open, (long)&a, 0, -1, perf_leader, 0, 0);
        if (fd < 0)
        {
            wf_sys_exit(80);
        }
        perf_leader = i == 0u ? (int)fd : perf_leader;
    }
#endif
    mark(P_EMPTY);
    mark(P_PREP);
}

__attribute__((noinline)) static void probe_end(WfEngine* e)
{
    mark(P_END);
    capture.mapped = e->elf_map != NULL;
    capture.direct = e->elf_data_off != 0u;
    capture.tokens = e->stats.total_tokens;
    capture.nsyms = e->sym_count - 1u;
    capture.nloc = e->local_sym_count;
    for (uint32_t i = 1u; i < e->sym_count; i += 1u)
    {
        const uint32_t off = e->syms[i].name_off;
        if (e->sym_remap[i] == 0u)
        {
            capture.omitted += 1u;
            continue;
        }
        uint32_t n = 0u;
        if ((off & BUSTER_WF_IDENT_SRC_BIT) != 0u)
        {
            const uint32_t id = off & ~BUSTER_WF_IDENT_SRC_BIT;
            const uint32_t src = e->ident_str_off[id] >> 31u;
            capture.id_src += src;
            capture.id_pool += 1u - src;
            n = e->ident_str_len[id];
        }
        else if (off != 0u && (off < e->str_pool_used || off >= e->asm_str_top))
        {
            capture.direct_pool += 1u;
            n = (uint32_t)strlen((const char*)e->str_pool + off);
        }
        else
        {
            capture.empty += 1u;
        }
        capture.lengths[(n > 0) + (n > 8) + (n > 16) + (n > 32) + (n > 64)] += 1u;
    }
    for (uint32_t k = 0; k < 2; k += 1)
    {
        const WfObjReloc* r = k == 0 ? e->relocs : e->data_relocs;
        capture.nrel[k] = k == 0 ? e->reloc_count : e->data_reloc_count;
        for (uint32_t i = 0; i < capture.nrel[k]; i += 1)
        {
            capture.section[k] += r[i].sym_idx >> 31;
        }
    }
#define TABLE(id, ptr, n) capture.buffers[id] = (Range){ (uintptr_t)(ptr), sizeof(*(ptr)) * (uintptr_t)(n) }
#ifdef IBS
    TABLE(SRC, e->src, e->src_arena_cap);
#else
    TABLE(SRC, e->src, e->src_arena_used);
#endif
    TABLE(POOL, e->str_pool, e->str_pool_cap);
    TABLE(OFFSETS, e->ident_str_off, e->ident_cap);
    TABLE(LENGTHS, e->ident_str_len, e->ident_cap);
    TABLE(SYMBOLS, e->syms, e->sym_count);
    TABLE(REMAP, e->sym_remap, e->sym_count);
    TABLE(TEXT_REL, e->relocs, capture.before > e->reloc_count ? capture.before : e->reloc_count);
    TABLE(DATA_REL, e->data_relocs, e->data_reloc_count);
    TABLE(RO, e->rodata, e->rodata_used);
    TABLE(DATA, e->data_sec, e->data_used);
    TABLE(TDATA, e->tdata, e->tdata_used);
    TABLE(OBJECT, e->elf_out, e->elf_out_size);
    const Elf64_Ehdr* header = (const Elf64_Ehdr*)e->elf_out;
    const Elf64_Shdr* sections = (const Elf64_Shdr*)(e->elf_out + header->e_shoff);
    const char* names = (const char*)e->elf_out + sections[header->e_shstrndx].sh_offset;
    for (uint32_t i = 1u; i < header->e_shnum; i += 1u)
    {
        static const char* const keys[] = { ".text", ".rodata", ".data", ".tdata", ".rela.text", ".rela.data", ".eh_frame", ".symtab", ".strtab" };
        const char* name = names + sections[i].sh_name;
        for (unsigned j = 0u; j < sizeof(keys) / sizeof(keys[0]); j += 1u)
        {
            if (strcmp(name, keys[j]) == 0)
            {
                TABLE(O_TEXT + j, e->elf_out + sections[i].sh_offset, sections[i].sh_size);
            }
        }
        if (strcmp(name, ".rela.eh_frame") == 0)
        {
            capture.nframe = (uint32_t)(sections[i].sh_size / sizeof(Elf64_Rela));
        }
    }
#undef TABLE
}

static void probe_finish(void)
{
    mark(P_DONE);
    if (wf_sys_write_raw(STDOUT_FILENO, &capture, sizeof(capture)) != sizeof(capture))
    {
        wf_sys_exit(82);
    }
}
#define PROBE_BEGIN() probe_begin(eng)
#define MEASURE(phase) mark(phase)
#define PROBE_END() probe_end(eng)
#define PROBE_FINISH() probe_finish()
#endif
#endif
