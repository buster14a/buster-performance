// col_trace.c: marks in the tape generator (included by c_tape_cc.c under BUSTER_TAPE_TRACE). A mark closes an
// interval and opens the next. In the capture run a mark records where the generator is (token, code offset, frame,
// relocation counts), the code written since the last mark as it is now (before any later patch), and the binding
// of every identifier token passed since; in a timed run it reads one hardware counter by rdpmc and adds the
// interval's count to its sum, and does nothing else.
#ifndef COL_TRACE_C
#define COL_TRACE_C

#include <linux/perf_event.h>
#include <stdio.h>
#include <sys/syscall.h>
#include <x86intrin.h>

enum
{
    COL_MARK_FILE = 0,     // a file-scope declaration starts (tape_cc_compile's loop)
    COL_MARK_FN_ENTER,     // tape_cc_function starts: the prologue and the parameters follow
    COL_MARK_STEP,         // the statement loop's top
    COL_MARK_BODY_END,     // after the statement's switch, before tape_cc_statement_end
    COL_MARK_FN_EXIT,      // after the statement loop
    COL_MARK_UNIT_END
};

typedef struct ColMark ColMark;
struct ColMark
{
    uint32_t pos;          // the current token
    uint32_t cp;           // the code's offset in .text
    int32_t locals;
    uint32_t relocs;       // .text's relocations so far
    uint32_t fixups;
    uint32_t snap;         // where the code written since the last mark starts in the snapshot
    uint16_t controls;
    uint8_t tag;
    uint8_t scope;
    uint32_t pad;
};
_Static_assert(sizeof(ColMark) == 32u, "a mark is 32 bytes");

#define COL_MARKS_MAX (UINT32_C(1) << 20)
#define COL_SNAP_MAX (UINT32_C(1) << 22)
#define COL_TOKENS_MAX (UINT32_C(1) << 20)

typedef struct ColTrace ColTrace;
struct ColTrace
{
    uint32_t mode;         // 0: off; 1: capture; 2: timed
    uint32_t count;
    ColMark* marks;
    uint8_t* snap;
    uint32_t snap_used;
    TapeValue* bindings;   // by token
    uint64_t* sums;        // by mark: the counter's count from that mark to the next, summed over the timed runs
    uint64_t last;
    volatile struct perf_event_mmap_page* page;
    int fd;
};
static ColTrace col_trace;

static inline __attribute__((always_inline)) uint64_t col_counter(void)
{
    volatile struct perf_event_mmap_page* const page = col_trace.page;
    uint64_t count;
    uint32_t seq;
    do
    {
        seq = page->lock;
        __asm__ volatile("" ::: "memory");
        const uint32_t index = page->index;
        count = (uint64_t)page->offset;
        if (index != 0)
        {
            const uint32_t width = page->pmc_width;
            uint64_t pmc = __rdpmc((int)(index - 1u));
            pmc <<= 64u - width;
            count += (uint64_t)((int64_t)pmc >> (64u - width));
        }
        __asm__ volatile("" ::: "memory");
    } while (page->lock != seq);
    return count;
}

static bool col_counter_open(uint32_t type, uint64_t config)
{
    struct perf_event_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.type = type;
    attr.size = sizeof(attr);
    attr.config = config;
    attr.exclude_kernel = 1;
    attr.exclude_hv = 1;
    attr.pinned = 1;
    col_trace.fd = (int)syscall(SYS_perf_event_open, &attr, 0, -1, -1, 0);
    bool ok = col_trace.fd >= 0;
    if (ok)
    {
        void* const page = mmap(NULL, 4096, PROT_READ, MAP_SHARED, col_trace.fd, 0);
        ok = page != MAP_FAILED;
        col_trace.page = ok ? (volatile struct perf_event_mmap_page*)page : NULL;
        ok = ok && col_trace.page->cap_user_rdpmc != 0 && col_trace.page->index != 0;
    }
    return ok;
}

static __attribute__((noinline)) void col_mark_capture(const TapeCC* cc, uint32_t tag)
{
    ColTrace* const t = &col_trace;
    if (t->count < COL_MARKS_MAX)
    {
        const uint32_t cp = (uint32_t)(cc->cp - cc->text);
        ColMark* const mark = t->marks + t->count;
        *mark = (ColMark){ .pos = cc->pos, .cp = cp, .locals = cc->locals, .relocs = cc->compiled->reloc_counts[TAPE_SECTION_TEXT], .fixups = cc->compiled->fixup_count,
                           .snap = t->snap_used, .controls = (uint16_t)cc->control_count, .tag = (uint8_t)tag, .scope = (uint8_t)cc->scope_depth, .pad = cc->dead };
        if (t->count != 0)
        {
            const ColMark* const before = mark - 1;
            if (cp >= before->cp && t->snap_used + (cp - before->cp) <= COL_SNAP_MAX)
            {
                memcpy(t->snap + t->snap_used, cc->text + before->cp, cp - before->cp);
                t->snap_used += cp - before->cp;
            }
            for (uint32_t i = before->pos; i < cc->pos && i < COL_TOKENS_MAX; i += 1)
            {
                if (cc->kinds[i] == TAPE_IDENT && cc->data[i] < cc->ident_capacity)
                {
                    t->bindings[i] = cc->bindings[cc->data[i]];
                }
            }
        }
        t->count += 1;
    }
}

static inline __attribute__((always_inline)) void col_mark(const TapeCC* cc, uint32_t tag)
{
    ColTrace* const t = &col_trace;
    if (t->mode == 2)
    {
        const uint64_t now = col_counter();
        t->sums[t->count] += now - t->last;
        t->last = now;
        t->count += 1;
    }
    else if (t->mode == 1)
    {
        col_mark_capture(cc, tag);
    }
}

#endif
