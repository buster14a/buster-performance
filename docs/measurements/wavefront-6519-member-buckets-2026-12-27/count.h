// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Untimed only. Read the anonymous resident footprint separately from the
// ranges that overlap the member store and directory (including shared THPs).
static uint32_t queries;
static uint32_t misses;
static uint32_t reads;
static uint32_t writes;
static uint32_t translated_reads;
static uint32_t translated_writes;
static uint32_t empty_reads;
static uint32_t initial_store;
static uint32_t initial_order;
static uint32_t initial_anon;

static uint32_t resident(const void* ptr, uint32_t size)
{
    uint32_t bytes = 0u;
    if (ptr != NULL)
    {
        unsigned char status[129];
        const uintptr_t start = (uintptr_t)ptr & ~(uintptr_t)4095u;
        const uint32_t n = size + (uint32_t)((uintptr_t)ptr - start);
        if (n > sizeof(status) * 4096u || wf_sys_call3(SYS_mincore, (long)start, n, (long)status) < 0)
        {
            wf_sys_exit(91);
        }
        for (uint32_t i = 0u; i < (n + 4095u) / 4096u; i += 1u)
        {
            bytes += (status[i] & 1u) * 4096u;
        }
    }
    return bytes;
}

static uint32_t anonymous_bytes(void)
{
    char text[2048];
    const long fd = wf_sys_call3(SYS_open, (long)"/proc/self/smaps_rollup", O_RDONLY, 0);
    const long n = wf_sys_call3(SYS_read, fd, (long)text, sizeof(text));
    uint32_t bytes = 0u;
    if (wf_sys_call3(SYS_close, fd, 0, 0) < 0 || n <= 0)
    {
        wf_sys_exit(92);
    }
    for (long i = 0; i + 10 < n; i += 1)
    {
        if (memcmp(text + i, "Anonymous:", 10) == 0)
        {
            i += 10;
            while (i < n && text[i] == ' ')
            {
                i += 1;
            }
            while (i < n && text[i] >= '0' && text[i] <= '9')
            {
                bytes = bytes * 10u + (uint32_t)(text[i] - '0');
                i += 1;
            }
            break;
        }
    }
    if (bytes == 0u)
    {
        wf_sys_exit(93);
    }
    return bytes * 1024u;
}

static void record_memory(WfEngine* e, uint32_t flags, bool init)
{
    const uint16_t* order = NULL;
    uint32_t assigned = 0u;
#if BUSTER_COUNT_DIRECTORY
    order = e->member_order;
    assigned = e->member_next;
#endif
    const uint32_t store = resident(e->members, BUSTER_WF_MEMB_SETS * sizeof(WfMemberSet));
    const uint32_t directory = resident(order, BUSTER_WF_MEMB_SETS * sizeof(uint16_t));
    const uint32_t anon = anonymous_bytes();
    if (init)
    {
        initial_store = store;
        initial_order = directory;
        initial_anon = anon;
    }
    else
    {
        const uint32_t values[] = {
            flags,
            order != NULL,
            assigned,
            e->memb_dirty_count,
            queries,
            misses,
            reads,
            translated_reads,
            empty_reads,
            writes,
            translated_writes,
            initial_store,
            store,
            initial_order,
            directory,
            initial_anon,
            anon,
            e->struct_field_count,
            e->elf_out_size,
        };
        char buf[512] = "count";
        uint32_t n = 5u;
        for (size_t i = 0u; i < sizeof(values) / sizeof(values[0]); i += 1u)
        {
            buf[n++] = '\t';
            n += wf_str_u32(buf + n, values[i]);
        }
        buf[n++] = '\n';
        if (wf_sys_call3(SYS_write, 2, (long)buf, n) != n)
        {
            wf_sys_exit(94);
        }
    }
}
