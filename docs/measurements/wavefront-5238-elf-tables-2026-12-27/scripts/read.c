// Extract cold ELF_WRITE counters and identifier counts from the diagnostic driver's captures.
// Also group IBS loads and stores by the backing allocation from the same process.
#define OFFLINE 1
#include "elf_probe.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <inttypes.h>

static const char* const phases[] = {
    "empty", "prep", "null", "fold", "got", "tls", "unnamed", "eh_measure", "layout", "sections",
    "eh_write", "sym_str", "rela_text", "rela_data", "rela_tdata", "tail", "census", "file"
};
static const char* const tables[] = {
    "src", "str_pool", "ident_str_off", "ident_str_len", "syms", "sym_remap", "relocs", "data_relocs", "rodata", "data", "tdata",
    "out_text", "out_rodata", "out_data", "out_tdata", "out_rela_text", "out_rela_data", "out_eh", "out_symtab", "out_strtab", "out_other", "other"
};
#define MAX_CAPTURES 2048
static Capture captures[MAX_CAPTURES];
static uint32_t count;

static void extract(Capture* c, unsigned rep)
{
    if (rep == 0u)
    {
        printf("# mapped=%ld direct_data=%ld tokens=%lu user_syms=%u local=%u omitted=%u id_src=%u id_pool=%u pool=%u empty=%u fdes=%u\n",
               c->mapped, c->direct, c->tokens, c->nsyms, c->nloc, c->omitted, c->id_src, c->id_pool, c->direct_pool, c->empty, c->nframe);
        printf("# lengths(0,1-8,9-16,17-32,33-64,65+)=%u,%u,%u,%u,%u,%u pre_text=%u final_text=%u section_text=%u final_data=%u section_data=%u\n",
               c->lengths[0], c->lengths[1], c->lengths[2], c->lengths[3], c->lengths[4], c->lengths[5], c->before,
               c->nrel[0], c->section[0], c->nrel[1], c->section[1]);
        for (uint32_t t = 0u; t < OTHER; t += 1u)
        {
            printf("# %s bytes=%lu\n", tables[t], c->buffers[t].size);
        }
        puts("sample\tphase\tcycles\tinsns\tL1D_miss\tBE_stall\tenabled_ns\trunning_ns\tTSC");
    }
    else if (memcmp(&captures[0].mapped, &c->mapped, offsetof(Capture, buffers) - offsetof(Capture, mapped)) != 0)
    {
        fprintf(stderr, "input changed in repetition %u\n", rep);
        exit(1);
    }
    for (unsigned i = P_EMPTY; i < P_DONE; i += 1u)
    {
        Sample* a = &c->data[i];
        Sample* b = a + 1;
        if (b->enabled <= a->enabled || b->running - a->running < 0.995 * (b->enabled - a->enabled))
        {
            fprintf(stderr, "missing or multiplexed %s\n", phases[i]);
            exit(1);
        }
        if (i != P_END)
        {
            printf("%u\t%s", rep, phases[i]);
            for (unsigned j = 0u; j < 4u; j += 1u)
            {
                printf("\t%lu", b->counters[j] - a->counters[j]);
            }
            printf("\t%lu\t%lu\t%lu\n", b->enabled - a->enabled, b->running - a->running, b->ticks - a->ticks);
        }
    }
}

static int order(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return (x > y) - (x < y);
}

static void report(void)
{
    double all[P_COUNT + 2][6][MAX_CAPTURES] = { 0 };
    for (uint32_t i = 0; i < count; i += 1)
    {
        for (unsigned p = 0; p < P_DONE; p += 1)
        {
            const Sample* a = &captures[i].data[p];
            const Sample* b = a + 1;
            for (unsigned j = 0; j < 6; j += 1)
            {
                const double val = j < 4 ? b->counters[j] - a->counters[j] : j == 4 ? b->enabled - a->enabled : b->ticks - a->ticks;
                all[p][j][i] = val;
                if (p != P_EMPTY && p != P_END)
                {
                    all[P_DONE][j][i] += val;
                }
                if ((p >= P_TESTS && p <= P_UNNAMED) || (p >= P_SYMBOLS && p <= P_TDATA))
                {
                    all[P_COUNT][j][i] += val;
                }
                if (p >= P_SYMBOLS && p <= P_TDATA)
                {
                    all[P_COUNT + 1][j][i] += val;
                }
            }
        }
    }
    puts("phase\tcycles\tinsns\tL1D_miss\tBE_stall\tenabled_ns\tTSC\tcyc_q1\tcyc_q3");
    for (unsigned p = 0; p < P_COUNT + 2; p += 1)
    {
        if (p != P_END)
        {
            printf("%s", p == P_DONE ? "total" : p == P_COUNT ? "symbol_and_reloc" : p == P_COUNT + 1 ? "pack" : phases[p]);
            for (unsigned j = 0; j < 6; j += 1)
            {
                qsort(all[p][j], count, sizeof(double), order);
                printf("\t%.0f", all[p][j][count / 2]);
            }
            printf("\t%.0f\t%.0f\n", all[p][0][count / 4], all[p][0][3 * count / 4]);
        }
    }
}

static void ibs(FILE* f, FILE* slow)
{
    uint64_t results[P_COUNT][BUFFERS][8] = { 0 };
    unsigned long time;
    long pid;
    uintptr_t addr;
    unsigned long src;
    unsigned long weight;
    char symbol[256];
    while (fscanf(f, "%ld %lu %" SCNxPTR " %lx %lu %255s", &pid, &time, &addr, &src, &weight, symbol) == 6)
    {
        Capture* c = NULL;
        for (unsigned i = 0u; c == NULL && i < count; i += 1u)
        {
            c = captures[i].pid == pid ? &captures[i] : NULL;
        }
        if (c == NULL)
        {
            fprintf(stderr, "pid %ld missing\n", pid);
            exit(1);
        }
        if (time < c->data[P_PREP].ticks || time >= c->data[P_END].ticks)
        {
            continue;
        }
        unsigned p = P_PREP;
        while (time >= c->data[p + 1].ticks)
        {
            p += 1;
        }
        uint64_t (*stats)[8] = results[p];
        unsigned j = 0;
        while (j < OTHER && addr - c->buffers[j].start >= c->buffers[j].size)
        {
            j += 1;
        }
        // perf_mem_data_src from linux/perf_event.h. IBS source-level skid is not used for address matching.
        union perf_mem_data_src ds = { .val = src };
        if ((ds.mem_op & PERF_MEM_OP_LOAD) != 0)
        {
            if (slow != NULL)
            {
                fprintf(slow, "%s\t%s\t%s\t%lu\t%lu\t%u\n", phases[p], tables[j], symbol, weight, addr & 4095u, (unsigned)ds.mem_lvl);
            }
            stats[j][0] += 1;
            stats[j][1] += weight;
            stats[j][2] += (ds.mem_lvl & PERF_MEM_LVL_L1) != 0;
            stats[j][3] += (ds.mem_lvl & PERF_MEM_LVL_L2) != 0;
            stats[j][4] += (ds.mem_lvl & PERF_MEM_LVL_L3) != 0;
            stats[j][5] += (ds.mem_lvl & PERF_MEM_LVL_LOC_RAM) != 0;
            stats[j][6] += weight > 80;
        }
        if ((ds.mem_op & PERF_MEM_OP_STORE) != 0)
        {
            stats[j][7] += 1;
        }
    }
    if (!feof(f))
    {
        fprintf(stderr, "bad IBS record\n");
        exit(1);
    }
    puts("phase\ttable\tloads\tweight\tL1\tL2\tL3\tRAM\tgt80\tstores");
    uint64_t n = 0;
    for (unsigned j = 0; j < BUFFERS; j += 1)
    {
        for (unsigned p = P_PREP; p < P_END; p += 1)
        {
            for (unsigned k = 0; k < 8; k += 1)
            {
                results[0][j][k] += results[p][j][k];
            }
        }
        n += results[0][j][0] + results[0][j][7];
    }
    for (unsigned p = 0; p < P_END; p += 1)
    {
        for (unsigned j = 0; j < BUFFERS; j += 1)
        {
            const uint64_t* r = results[p][j];
            if (p == 0 || r[0] + r[7] > 0)
            {
                printf("%s\t%s", p == 0 ? "all" : phases[p], tables[j]);
                for (unsigned k = 0; k < 8; k += 1)
                {
                    printf("\t%lu", r[k]);
                }
                putchar('\n');
            }
        }
    }
    if (n == 0)
    {
        exit(1);
    }
}

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        exit(2);
    }
    FILE* f = fopen(argv[1], "rb");
    const unsigned nr = (unsigned)strtoul(argv[2], NULL, 10);
    if (!f || nr == 0u || nr > MAX_CAPTURES || (count = fread(captures, sizeof(Capture), nr, f)) != nr || fgetc(f) != EOF)
    {
        fprintf(stderr, "capture count %u, expected %u\n", count, nr);
        exit(1);
    }
    fclose(f);
    if (argc == 3)
    {
        for (unsigned i = 0u; i < count; i += 1u)
        {
            extract(&captures[i], i);
        }
    }
    else if (strcmp(argv[3], "--summary") == 0)
    {
        report();
    }
    else
    {
        FILE* file = fopen(argv[3], "r");
        if (!file)
        {
            exit(1);
        }
        FILE* slow = argc == 5 ? fopen(argv[4], "w") : NULL;
        if (argc == 5 && slow == NULL)
        {
            exit(1);
        }
        ibs(file, slow);
        if (slow != NULL)
        {
            fclose(slow);
        }
        fclose(file);
    }
    return 0;
}
