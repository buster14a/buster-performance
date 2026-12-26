// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Single-TU memory census, never present in a timed compiler. Count resident
// pages in selected ranges. Ranges can overlap (especially with THP).
#include <sys/resource.h>
static uint64_t image_init[6];

static uint64_t image_faults(void)
{
    struct rusage r;
    if (wf_sys_call3(SYS_getrusage, RUSAGE_SELF, (long)&r, 0) < 0)
    {
        wf_sys_exit(81);
    }
    return (uint64_t)r.ru_minflt;
}

static uint64_t image_pages(const void* ptr, uint64_t length)
{
    unsigned char status[4096];
    uint64_t count = 0;
    uintptr_t base = (uintptr_t)ptr & ~(uintptr_t)4095u;
    length += (uintptr_t)ptr - base;
    while (length)
    {
        const uint64_t n = length > (sizeof(status) << 12) ? (sizeof(status) << 12) : length;
        if (wf_sys_call3(SYS_mincore, (long)base, (long)n, (long)status) < 0)
        {
            wf_sys_exit(82);
        }
        for (uint64_t i = 0; i < (n + 4095u) >> 12; ++i)
        {
            count += status[i] & 1u;
        }
        base += n;
        length -= n;
    }
    return count;
}

static void image_note(WfEngine* e, const char* path)
{
    const uint64_t fields[] = {
        image_init[0], image_init[1], image_init[2], image_init[3], image_init[4], image_init[5],
        image_faults(),
        image_pages(e, sizeof(*e)),
        image_pages(e->members, (uint64_t)BUSTER_WF_MEMB_SETS * sizeof(WfMemberSet)),
        image_pages(e->label_off, (uint64_t)(BUSTER_WF_LABEL_OFF_CAP + 1u) * sizeof(uint32_t)),
        image_pages(e->tile, sizeof(WfTile)),
        image_pages(e->src_arena + BUSTER_WF_VFS_ARENA_BASE, BUSTER_WF_HUGE_PAGE),
        image_pages(e->l2_idents, (uint64_t)BUSTER_WF_L2_SETS * sizeof(WfL2Set)),
        image_pages(e->src_arena, 65536u),
        image_pages(e->slab.base, e->slab.persistent_end),
        e->memb_dirty_count,
        e->vfs_used,
        e->vfs_floor,
        e->vfs_populated,
        e->t1s_shift,
        e->t1_shift,
        e->elf_out_size,
        e->struct_count,
    };
    char text[1024] = "page\t";
    size_t n = 5u;
    const char* base = strrchr(path, '/');
    base = base ? base + 1 : path;
    if (strlen(base) > 255u)
    {
        wf_sys_exit(80);
    }
    memcpy(text + n, base, strlen(base));
    n += strlen(base);
    for (size_t i = 0u; i < sizeof(fields) / sizeof(fields[0]); ++i)
    {
        char digits[24];
        size_t used = 0;
        uint64_t v = fields[i];
        do
        {
            digits[used++] = (char)('0' + v % 10);
            v /= 10;
        }
        while (v != 0u);
        text[n++] = '\t';
        while (used)
        {
            text[n++] = digits[--used];
        }
    }
    text[n++] = '\n';
    if (wf_sys_call3(SYS_write, 2, (long)text, (long)n) != (long)n)
    {
        wf_sys_exit(81);
    }
}
