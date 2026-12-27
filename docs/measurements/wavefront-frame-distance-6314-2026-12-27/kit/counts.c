// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// Join by address, never by Callgrind's guesses at function boundaries.
// Only non-PIE executables, unstripped. Check every linked function's size
// and address against the input object before using a single event.
#include "decode.c"

static int function_name(const void* key, const void* f)
{
    return strcmp(key, ((const WfObjFunc*)f)->name);
}

static uint64_t linked_start(const Image* image, const char* exe)
{
    const WfObj* const obj = &image->obj;
    char* args[] = { "nm", "-S", "--defined-only", (char*)exe, NULL };
    char* const text = wf_obj_run(args, NULL, 0);
    require(text != NULL, "nm failed", 0);
    bool* const seen = allocate(obj->funcs.count, sizeof(*seen));
    uint32_t covered = 0;
    uint64_t slide = 0;
    for (char* line = strtok(text, "\n"); line != NULL; line = strtok(NULL, "\n"))
    {
        uint64_t addr;
        uint64_t size;
        char type;
        char name[2048];
        if (sscanf(line, "%" SCNx64 " %" SCNx64 " %c %2047s", &addr, &size, &type, name) == 4 &&
            (type == 'T' || type == 't'))
        {
            const WfObjFunc* const funcs = obj->funcs.data;
            const WfObjFunc* const f = bsearch(name, funcs, obj->funcs.count, sizeof(*funcs), function_name);
            if (f != NULL)
            {
                const uint32_t k = (uint32_t)(f - funcs);
                require(!seen[k] && f->end - f->start == size && addr > f->start &&
                        (covered == 0 || f->start + slide == addr), "linked function shifted or resized", addr);
                seen[k] = true;
                slide = addr - f->start;
                covered += 1;
            }
        }
    }
    require(covered == obj->funcs.count && covered > 0, "missing linked functions", covered);
    free(text);
    free(seen);
    return slide;
}

static void count_executed(Image* image, const char* exe, const char* path)
{
    const WfObj* const obj = &image->obj;
    const WfObjInsn* const ins = obj->insns.data;
    const uint64_t slide = linked_start(image, exe);
    const uint64_t end = slide + obj->sections[obj->text_section].sh_size;
    image->hits = allocate(obj->insns.count, sizeof(*image->hits));
    FILE* const file = fopen(path, "r");
    require(file != NULL, "no Callgrind log", 0);
    char line[8192];
    bool child = false;
    bool instr = false;
    bool ir = false;
    uint64_t summary = 0;
    uint64_t totals = 0;
    uint64_t direct = 0;
    while (fgets(line, sizeof(line), file) != NULL)
    {
        require(strchr(line, '\n') != NULL, "truncated event", direct);
        if (strncmp(line, "0x", 2) == 0)
        {
            uint64_t addr;
            uint64_t n;
            char tail;
            require(sscanf(line, "%" SCNx64 " %" SCNu64 " %c", &addr, &n, &tail) == 2, "event", direct);
            if (!child)
            {
                direct += n;
                if (addr >= slide && addr < end)
                {
                    const uint32_t i = wf_obj_insn_at(obj, addr - slide);
                    require(i < obj->insns.count && ins[i].addr == addr - slide && !ins[i].padding, "PC outside code", addr);
                    image->hits[i] += n;
                    image->executed += n;
                }
            }
            child = false;
        }
        else
        {
            require(!child, "missing inclusive row", direct);
            child = strncmp(line, "calls=", 6) == 0;
            instr |= strcmp(line, "positions: instr\n") == 0;
            ir |= strcmp(line, "events: Ir\n") == 0;
            (void)sscanf(line, "summary: %" SCNu64, &summary);
            (void)sscanf(line, "totals: %" SCNu64, &totals);
        }
    }
    require(!ferror(file) && !child && instr && ir && summary == totals && totals == direct &&
            image->executed != 0 && image->executed <= direct, "wrong or incomplete Ir totals", direct);
    image->process = direct;
    fclose(file);
}

typedef struct Sample Sample;
struct Sample
{
    uint64_t insns;
    uint64_t bytes;
    uint64_t neg;
    uint64_t long_form;
    uint64_t lea;
    uint64_t lea_long;
    uint64_t saves;
    uint64_t rsp;
    uint64_t incoming;
    uint64_t sites;
    uint64_t long_sites;
};

static void print_sample(const Sample* s, const char* name)
{
    printf("%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64
           "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n",
           name, s->insns, s->bytes, s->neg, s->long_form, s->lea, s->lea_long, s->saves, s->rsp, s->incoming, s->sites, s->long_sites);
}

static void summarize(const Image* image)
{
    const WfObj* const obj = &image->obj;
    const WfObjFunc* const funcs = obj->funcs.data;
    const WfObjInsn* const ins = obj->insns.data;
    Sample all = { 0 };
    puts("function\tIr\tlength_x_Ir\trbp_neg\tdisp32\tlea\tlea32\tsaved_area\trsp\trbp_nonneg\tnegative_sites_seen\tlong_sites_seen");
    for (uint32_t k = 0; k < obj->funcs.count; k += 1)
    {
        const WfObjFunc* const f = &funcs[k];
        Sample here = { 0 };
        Sample* const bins[] = { &here, &all };
        for (uint32_t i = f->insn_first; i < f->insn_end; i += 1)
        {
            const Reference r = image->refs[i];
            const uint64_t n = image->hits[i];
            for (size_t j = 0; j < 2; j += 1)
            {
                Sample* const s = bins[j];
                s->insns += n;
                s->bytes += n * ins[i].size;
                if (r.base_bp && r.disp < 0)
                {
                    s->neg += n;
                    s->long_form += (r.bytes == 4) * n;
                    s->lea += r.lea * n;
                    s->lea_long += (r.lea && r.bytes == 4) * n;
                    s->saves += (r.disp >= -8 * image->saves[k]) * n;
                    s->sites += n > 0;
                    s->long_sites += n > 0 && r.bytes == 4;
                }
                else
                {
                    s->rsp += (r.width != 0 && !r.base_bp) * n;
                    s->incoming += r.base_bp * n;
                }
            }
        }
        if (here.insns != 0)
        {
            print_sample(&here, f->name);
        }
    }
    require(all.insns == image->executed, "unmapped instructions", image->executed - all.insns);
    print_sample(&all, "OBJECT");
    printf("PROCESS\t%" PRIu64 "\t-\t-\t-\t-\t-\t-\t-\t-\t-\t-\n", image->process);
}

#ifndef BUSTER_FRAME_LIBRARY
int main(int argc, char** argv)
{
    require(argc == 4, "usage: counts OBJECT EXECUTABLE CALLGRIND", argc);
    Image image = { 0 };
    decode(&image, argv[1]);
    count_executed(&image, argv[2], argv[3]);
    summarize(&image);
    release(&image);
    return EXIT_SUCCESS;
}
#endif
