// step.c: exact per-instruction census of one process, by single-stepping it with ptrace.
//   step TABLE OUT ENG_BASE ENG_SIZE RODATA_LO RODATA_HI IMAGE_RW_LO IMAGE_RW_HI -- PROGRAM ARGS...
// TABLE is prep.py's instruction table. For every executed instruction it keeps: executions, the class of the address
// of its memory operand (stack, engine global, read-only image, writable image, other), whether that address is the
// same on every execution, and for the engine global, loads and stores per byte offset. Conditional and indirect
// branches run through a TAGE-style predictor model, and each mispredict is charged to the nearest loads (up to three,
// with their age in instructions) that feed the branch's condition through general-purpose registers and flags.
// The predictor is a model, not Zen 5's; total mispredicts are compared with the 9700X's counters in the record.
#define _GNU_SOURCE
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ptrace.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct
{
    uint64_t addr;
    uint32_t len;
    uint32_t flags;
    uint8_t base;
    uint8_t index;
    uint8_t scale;
    uint8_t size;
    uint16_t rmask;
    uint16_t wmask;
    int64_t disp;
    uint64_t target;
    uint32_t func;
    uint32_t lat;
} Ins;

enum
{
    F_COND = 1 << 0,
    F_CALL = 1 << 1,
    F_RET = 1 << 2,
    F_IJMP = 1 << 3,
    F_PUSH = 1 << 4,
    F_POP = 1 << 5,
    F_WFLAGS = 1 << 6,
    F_RFLAGS = 1 << 7,
    F_LOAD = 1 << 8,
    F_STORE = 1 << 9,
    F_UNDEC = 1 << 10,
    F_JMP = 1 << 11,
    F_ICALL = 1 << 12,
    F_VSIB = 1 << 13,
    F_FUNC = 1 << 14,
    F_PUREMOV = 1 << 15,
};

enum
{
    C_STACK,
    C_ENG,
    C_RO,
    C_RW,
    C_OTHER,
    C_UNKNOWN,
    C_COUNT,
};

#define DEPTH 3
#define AGE_BUCKETS 6

typedef struct
{
    int32_t idx[DEPTH];
    uint64_t t[DEPTH];
    uint64_t ea[DEPTH];
    uint8_t cls[DEPTH];
    uint8_t state[DEPTH];
} Dep;

typedef struct
{
    uint64_t count;
    uint64_t taken;
    uint64_t mis;
    uint64_t crit[DEPTH];        // mispredicts this load fed, as nearest, second and third load of the chain, within 16 instructions
    uint64_t fed_exec[DEPTH];    // executions of cond/indirect branches this load fed likewise
    uint64_t mis_fed[C_COUNT];   // for a branch: mispredicts whose nearest feeding load (within 16) had this class
    uint64_t exec_fed[C_COUNT];  // for a branch: executions likewise
    uint64_t cls[C_COUNT];       // for a memory operand: executions by class of the address
    uint64_t ea_first;
    uint32_t ea_varies;
    uint32_t pad;
    uint64_t fwd[3];             // for a load: the last store to the same 8 bytes was within 16 stores, within 104, further or never
    uint64_t carried;            // for a store: the stored value depends on a load of the same address (state updated through memory)
    uint64_t carried_age;        // instructions between that load and this store, summed
    uint64_t removed;            // executions the register-resident counterfactual does not have (saves, spills, reloads of scalar state)
    double lat_gain[2];          // cycles of branch resolution the counterfactual saves at mispredicts this load is nearest to: slow and fast forwarding
} Stat;

// Timing model: four worlds. 0 real, forwarding 6 cycles; 1 counterfactual of 0; 2 real, forwarding 1 cycle (memory
// renaming); 3 counterfactual of 2. In a counterfactual, scalar state (stack slots and engine fields addressed without an
// index) lives in registers: its pure moves, pushes and pops do not exist and its value is ready when its producer is.
// Time is in cycles from the last mispredict; instructions dispatch DISPATCH_WIDTH a cycle; general-purpose registers
// and flags carry ready times; vector and mask registers are not tracked (their results are ready a cycle after dispatch).
#define WORLDS 4
#define FLAGS_REG 16
#define DISPATCH_WIDTH 4.0
#define LOAD_LATENCY 4.0
static const double forward_latency[WORLDS] = { 6.0, 6.0, 1.0, 1.0 };
static double ready[WORLDS][17];
static double world_time[WORLDS];
static double world_tail[WORLDS];
static double unattributed_gain[2];
static uint64_t removed_by_class[C_COUNT];
static uint32_t* store_epoch;
static double* store_ready[WORLDS];

#define STORE_TABLE_BITS 20
static uint64_t store_ea[1u << STORE_TABLE_BITS];
static uint64_t store_seq[1u << STORE_TABLE_BITS];
static uint64_t store_count;
// Where a stack load's value came from: the store's function, the calls executed since, and whether it was a push.
static uint32_t store_func[1u << STORE_TABLE_BITS];
static uint64_t store_calls[1u << STORE_TABLE_BITS];
static uint8_t store_push[1u << STORE_TABLE_BITS];
static uint64_t call_count;
enum
{
    X_POP_OF_PUSH,       // a pop of a pushed register: a save and its restore
    X_SAME_NO_CALL,      // stored by the same function, no call since: a spill for want of a register, or a local in memory
    X_SAME_ACROSS_CALL,  // stored by the same function, calls since: kept on the stack across a call
    X_OTHER_FUNCTION,    // stored by another function: an argument or result passed through memory
    X_UNKNOWN,
    X_COUNT,
};
static uint64_t (*xload)[X_COUNT];

static Ins* ins;
static uint64_t ins_count;
static uint32_t* rip_index;
static uint64_t text_lo;
static uint64_t text_hi;
static Stat* stats;
static uint32_t* eng_ld;
static uint32_t* eng_st;
static uint64_t age_hist[C_COUNT][AGE_BUCKETS];
static uint64_t age_hist_all[C_COUNT][AGE_BUCKETS];

// ---- predictor model: TAGE for conditional branches, a tagged target table for indirect ones ----
#define NT 12
#define LOGT 11
#define LOGB 14
static const int hist_len[NT] = { 4, 6, 10, 16, 25, 40, 64, 101, 160, 254, 403, 640 };
typedef struct
{
    int8_t ctr;
    uint8_t u;
    uint16_t tag;
} TageEntry;
static TageEntry tage[NT][1 << LOGT];
static int8_t bimodal[1 << LOGB];
static uint64_t ghist[12];
static uint64_t tage_tick;
static uint32_t rng_state = 0x12345u;

static uint32_t rng(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void hist_push(unsigned bits, unsigned n)
{
    for (unsigned i = 0; i < n; i += 1)
    {
        unsigned carry = (bits >> i) & 1u;
        for (int w = 0; w < 12; w += 1)
        {
            unsigned next = (unsigned)(ghist[w] >> 63);
            ghist[w] = (ghist[w] << 1) | carry;
            carry = next;
        }
    }
}

static uint64_t hist_hash(uint64_t pc, int length)
{
    uint64_t h = pc * 0x9E3779B97F4A7C15ull;
    int words = (length + 63) / 64;
    for (int w = 0; w < words; w += 1)
    {
        uint64_t v = ghist[w];
        int bits = length - w * 64;
        if (bits < 64)
        {
            v &= (1ull << bits) - 1;
        }
        h = (h ^ v) * 0xD6E8FEB86659FD93ull;
        h ^= h >> 29;
    }
    return h ^ (h >> 32);
}

static int tage_predict_update(uint64_t pc, int taken)
{
    uint32_t index[NT];
    uint16_t tag[NT];
    int provider = -1;
    int alt = -1;
    for (int j = 0; j < NT; j += 1)
    {
        uint64_t h = hist_hash(pc, hist_len[j]);
        index[j] = (uint32_t)(h & ((1u << LOGT) - 1));
        tag[j] = (uint16_t)((h >> 20) & 0xfff) | 1u;
    }
    for (int j = NT - 1; j >= 0; j -= 1)
    {
        if (tage[j][index[j]].tag == tag[j])
        {
            if (provider < 0)
            {
                provider = j;
            }
            else if (alt < 0)
            {
                alt = j;
            }
        }
    }
    uint32_t bi = (uint32_t)((pc ^ (pc >> LOGB)) & ((1u << LOGB) - 1));
    int base_pred = bimodal[bi] >= 0;
    int alt_pred = alt >= 0 ? tage[alt][index[alt]].ctr >= 0 : base_pred;
    int pred = provider >= 0 ? tage[provider][index[provider]].ctr >= 0 : base_pred;
    if (provider >= 0)
    {
        TageEntry* e = &tage[provider][index[provider]];
        if (e->u == 0 && (e->ctr == 0 || e->ctr == -1))
        {
            pred = alt_pred; // a newly allocated entry: trust the alternate
        }
    }
    int final_pred = pred;
    // update
    if (provider >= 0)
    {
        TageEntry* e = &tage[provider][index[provider]];
        int provider_pred = e->ctr >= 0;
        if (provider_pred != alt_pred)
        {
            if (provider_pred == taken)
            {
                if (e->u < 3)
                {
                    e->u += 1;
                }
            }
            else if (e->u > 0)
            {
                e->u -= 1;
            }
        }
        if (taken)
        {
            if (e->ctr < 3)
            {
                e->ctr += 1;
            }
        }
        else if (e->ctr > -4)
        {
            e->ctr -= 1;
        }
        if (alt < 0 || e->u == 0)
        {
            if (alt < 0)
            {
                if (taken)
                {
                    if (bimodal[bi] < 1)
                    {
                        bimodal[bi] += 1;
                    }
                }
                else if (bimodal[bi] > -2)
                {
                    bimodal[bi] -= 1;
                }
            }
        }
    }
    else
    {
        if (taken)
        {
            if (bimodal[bi] < 1)
            {
                bimodal[bi] += 1;
            }
        }
        else if (bimodal[bi] > -2)
        {
            bimodal[bi] -= 1;
        }
    }
    if (final_pred != taken && provider < NT - 1)
    {
        int start = provider + 1;
        if (start < NT - 1 && (rng() & 1u))
        {
            start += 1;
        }
        int allocated = 0;
        for (int j = start; j < NT && allocated == 0; j += 1)
        {
            TageEntry* e = &tage[j][index[j]];
            if (e->u == 0)
            {
                e->tag = tag[j];
                e->ctr = taken ? 0 : -1;
                allocated = 1;
            }
        }
        if (allocated == 0)
        {
            for (int j = start; j < NT; j += 1)
            {
                TageEntry* e = &tage[j][index[j]];
                if (e->u > 0)
                {
                    e->u -= 1;
                }
            }
        }
    }
    tage_tick += 1;
    if ((tage_tick & ((1u << 18) - 1)) == 0)
    {
        for (int j = 0; j < NT; j += 1)
        {
            for (int k = 0; k < (1 << LOGT); k += 1)
            {
                tage[j][k].u >>= 1;
            }
        }
    }
    return final_pred;
}

#define NI 5
#define LOGI 10
static const int ihist_len[NI] = { 0, 8, 20, 50, 120 };
typedef struct
{
    uint64_t target;
    uint16_t tag;
    int8_t ctr;
    uint8_t u;
} IndEntry;
static IndEntry ind[NI][1 << LOGI];

static int indirect_predict_update(uint64_t pc, uint64_t target)
{
    uint32_t index[NI];
    uint16_t tag[NI];
    int provider = -1;
    for (int j = 0; j < NI; j += 1)
    {
        uint64_t h = hist_hash(pc + 0x51ull, ihist_len[j]);
        index[j] = (uint32_t)(h & ((1u << LOGI) - 1));
        tag[j] = (uint16_t)((h >> 20) & 0xfff) | 1u;
    }
    for (int j = NI - 1; j >= 0 && provider < 0; j -= 1)
    {
        if (ind[j][index[j]].tag == tag[j])
        {
            provider = j;
        }
    }
    int correct = provider >= 0 && ind[provider][index[provider]].target == target;
    if (provider >= 0)
    {
        IndEntry* e = &ind[provider][index[provider]];
        if (correct)
        {
            if (e->ctr < 3)
            {
                e->ctr += 1;
            }
            if (e->u < 3)
            {
                e->u += 1;
            }
        }
        else
        {
            if (e->ctr > 0)
            {
                e->ctr -= 1;
            }
            else
            {
                e->target = target;
            }
            if (e->u > 0)
            {
                e->u -= 1;
            }
        }
    }
    if (!correct)
    {
        int allocated = 0;
        for (int j = provider + 1; j < NI && allocated == 0; j += 1)
        {
            IndEntry* e = &ind[j][index[j]];
            if (e->u == 0)
            {
                e->tag = tag[j];
                e->target = target;
                e->ctr = 0;
                allocated = 1;
            }
        }
        if (allocated == 0)
        {
            for (int j = provider + 1; j < NI; j += 1)
            {
                if (ind[j][index[j]].u > 0)
                {
                    ind[j][index[j]].u -= 1;
                }
            }
        }
    }
    return correct;
}

static void dep_clear(Dep* d)
{
    for (int k = 0; k < DEPTH; k += 1)
    {
        d->idx[k] = -1;
        d->t[k] = 0;
        d->ea[k] = 0;
        d->cls[k] = 0;
        d->state[k] = 0;
    }
}

static int age_bucket(uint64_t age)
{
    int b = 5;
    if (age <= 2)
    {
        b = 0;
    }
    else if (age <= 4)
    {
        b = 1;
    }
    else if (age <= 8)
    {
        b = 2;
    }
    else if (age <= 16)
    {
        b = 3;
    }
    else if (age <= 32)
    {
        b = 4;
    }
    return b;
}

int main(int argc, char** argv)
{
    int result = 1;
    if (argc >= 11 && strcmp(argv[9], "--") == 0)
    {
        FILE* f = fopen(argv[1], "rb");
        uint64_t eng_base = strtoull(argv[3], 0, 16);
        uint64_t eng_size = strtoull(argv[4], 0, 16);
        uint64_t ro_lo = strtoull(argv[5], 0, 16);
        uint64_t ro_hi = strtoull(argv[6], 0, 16);
        uint64_t rw_lo = strtoull(argv[7], 0, 16);
        uint64_t rw_hi = strtoull(argv[8], 0, 16);
        if (f && fread(&ins_count, 8, 1, f) == 1)
        {
            ins = malloc(ins_count * sizeof(Ins));
            if (fread(ins, sizeof(Ins), ins_count, f) != ins_count)
            {
                ins_count = 0;
            }
            fclose(f);
        }
        text_lo = ins[0].addr;
        text_hi = ins[ins_count - 1].addr + ins[ins_count - 1].len;
        rip_index = malloc((text_hi - text_lo) * sizeof(uint32_t));
        memset(rip_index, 0xff, (text_hi - text_lo) * sizeof(uint32_t));
        for (uint64_t i = 0; i < ins_count; i += 1)
        {
            rip_index[ins[i].addr - text_lo] = (uint32_t)i;
        }
        stats = calloc(ins_count, sizeof(Stat));
        xload = calloc(ins_count, sizeof(xload[0]));
        eng_ld = calloc(eng_size, sizeof(uint32_t));
        eng_st = calloc(eng_size, sizeof(uint32_t));
        store_epoch = calloc(1u << STORE_TABLE_BITS, sizeof(uint32_t));
        for (int w = 0; w < WORLDS; w += 1)
        {
            store_ready[w] = calloc(1u << STORE_TABLE_BITS, sizeof(double));
        }
        uint32_t epoch = 1;
        uint64_t n_real = 0;
        uint64_t n_cf = 0;
        uint64_t total_cf = 0;
        double pending_resolve[WORLDS] = { 0 };
        double pending_dispatch[WORLDS] = { 0 };

        pid_t pid = fork();
        if (pid == 0)
        {
            ptrace(PTRACE_TRACEME, 0, 0, 0);
            execv(argv[10], argv + 10);
            _exit(127);
        }
        int status = 0;
        waitpid(pid, &status, 0);
        ptrace(PTRACE_SETOPTIONS, pid, 0, PTRACE_O_EXITKILL);

        Dep dep[16];
        Dep flag_dep;
        for (int r = 0; r < 16; r += 1)
        {
            dep_clear(&dep[r]);
        }
        dep_clear(&flag_dep);
        uint64_t t = 0;
        uint64_t outside = 0;
        uint64_t rep_iterations = 0;
        uint64_t last_rip = 0;
        int64_t pending = -1; // branch awaiting its outcome
        Dep pending_dep;
        dep_clear(&pending_dep);
        uint64_t stack_top = 0;
        uint64_t rsp_min = ~0ull;
        uint64_t total_cond = 0;
        uint64_t total_cond_mis = 0;
        uint64_t total_ind = 0;
        uint64_t total_ind_mis = 0;
        int running = 1;
        while (running)
        {
            struct user_regs_struct regs;
            if (ptrace(PTRACE_GETREGS, pid, 0, &regs) != 0)
            {
                break;
            }
            uint64_t rip = regs.rip;
            if (stack_top == 0)
            {
                stack_top = (regs.rsp + 0xfffffull) & ~0xfffffull;
            }
            if (regs.rsp < rsp_min)
            {
                rsp_min = regs.rsp;
            }
            uint64_t g[16] = { regs.rax, regs.rcx, regs.rdx, regs.rbx, regs.rsp, regs.rbp, regs.rsi, regs.rdi, regs.r8, regs.r9, regs.r10, regs.r11, regs.r12, regs.r13, regs.r14, regs.r15 };
            // resolve the previous branch
            if (pending >= 0)
            {
                Ins* b = &ins[pending];
                Stat* bs = &stats[pending];
                int mis = 0;
                if (b->flags & F_COND)
                {
                    int taken = rip != b->addr + b->len;
                    bs->taken += (uint64_t)taken;
                    int pred = tage_predict_update(b->addr, taken);
                    mis = pred != taken;
                    hist_push((unsigned)taken, 1);
                    total_cond += 1;
                    total_cond_mis += (uint64_t)mis;
                }
                else
                {
                    mis = !indirect_predict_update(b->addr, rip);
                    hist_push((unsigned)((rip >> 2) ^ (rip >> 7)), 3);
                    total_ind += 1;
                    total_ind_mis += (uint64_t)mis;
                }
                bs->mis += (uint64_t)mis;
                if (mis)
                {
                    double gain[2];
                    for (int w = 0; w < WORLDS; w += 1)
                    {
                        world_time[w] += pending_resolve[w];
                        world_tail[w] += pending_resolve[w] - pending_dispatch[w];
                    }
                    gain[0] = (pending_resolve[0] - pending_dispatch[0]) - (pending_resolve[1] - pending_dispatch[1]);
                    gain[1] = (pending_resolve[2] - pending_dispatch[2]) - (pending_resolve[3] - pending_dispatch[3]);
                    int owner = -1;
                    for (int k = 0; k < DEPTH && owner < 0; k += 1)
                    {
                        if (pending_dep.idx[k] >= 0 && pending_dep.state[k])
                        {
                            owner = pending_dep.idx[k];
                        }
                    }
                    if (owner >= 0)
                    {
                        stats[owner].lat_gain[0] += gain[0];
                        stats[owner].lat_gain[1] += gain[1];
                    }
                    else
                    {
                        unattributed_gain[0] += gain[0];
                        unattributed_gain[1] += gain[1];
                    }
                    epoch += 1;
                    n_real = 0;
                    n_cf = 0;
                    memset(ready, 0, sizeof(ready));
                }
                int nearest_class = C_UNKNOWN;
                int have_nearest = 0;
                for (int k = 0; k < DEPTH; k += 1)
                {
                    if (pending_dep.idx[k] >= 0)
                    {
                        uint64_t age = (t - 1) - pending_dep.t[k];
                        if (k == 0)
                        {
                            age_hist_all[pending_dep.cls[k]][age_bucket(age)] += 1;
                            if (mis)
                            {
                                age_hist[pending_dep.cls[k]][age_bucket(age)] += 1;
                            }
                        }
                        if (age <= 16)
                        {
                            stats[pending_dep.idx[k]].fed_exec[k] += 1;
                            if (mis)
                            {
                                stats[pending_dep.idx[k]].crit[k] += 1;
                            }
                            if (k == 0)
                            {
                                nearest_class = pending_dep.cls[k];
                                have_nearest = 1;
                            }
                        }
                    }
                }
                if (have_nearest)
                {
                    bs->exec_fed[nearest_class] += 1;
                    if (mis)
                    {
                        bs->mis_fed[nearest_class] += 1;
                    }
                }
                pending = -1;
            }
            if (rip == last_rip)
            {
                rep_iterations += 1;
            }
            else if (rip >= text_lo && rip < text_hi && rip_index[rip - text_lo] != 0xffffffffu)
            {
                uint32_t i = rip_index[rip - text_lo];
                Ins* in = &ins[i];
                Stat* s = &stats[i];
                s->count += 1;
                uint32_t fl = in->flags;
                Dep src;
                dep_clear(&src);
                int has_class = 0;
                int cls = C_UNKNOWN;
                uint64_t ea = 0;
                int is_load = (fl & (F_LOAD | F_POP | F_RET)) != 0;
                int is_store = (fl & (F_STORE | F_PUSH | F_CALL)) != 0;
                if (fl & (F_PUSH | F_CALL))
                {
                    ea = g[4] - 8;
                    has_class = 1;
                }
                else if (fl & (F_POP | F_RET))
                {
                    ea = g[4];
                    has_class = 1;
                }
                else if (fl & (F_LOAD | F_STORE))
                {
                    if (in->base == 254 || in->index == 254)
                    {
                        has_class = 0;
                        s->cls[C_UNKNOWN] += 1;
                    }
                    else
                    {
                        ea = (uint64_t)in->disp;
                        if (in->base < 16)
                        {
                            ea += g[in->base];
                        }
                        if (in->index < 16)
                        {
                            ea += g[in->index] * in->scale;
                        }
                        has_class = 1;
                    }
                }
                if (has_class)
                {
                    if (ea < stack_top && ea >= stack_top - (8ull << 20))
                    {
                        cls = C_STACK;
                    }
                    else if (ea >= eng_base && ea < eng_base + eng_size)
                    {
                        cls = C_ENG;
                        if (is_load && !(fl & (F_PUSH | F_CALL)))
                        {
                            eng_ld[ea - eng_base] += 1;
                        }
                        if (is_store)
                        {
                            eng_st[ea - eng_base] += 1;
                        }
                    }
                    else if (ea >= ro_lo && ea < ro_hi)
                    {
                        cls = C_RO;
                    }
                    else if (ea >= rw_lo && ea < rw_hi)
                    {
                        cls = C_RW;
                    }
                    else
                    {
                        cls = C_OTHER;
                    }
                    s->cls[cls] += 1;
                    if (s->count == 1)
                    {
                        s->ea_first = ea;
                    }
                    else if (ea != s->ea_first)
                    {
                        s->ea_varies = 1;
                    }
                }
                // timing model
                int memory_source = is_load && (fl & (F_LOAD | F_POP)) != 0;
                int scalar_state = has_class && in->index == 255 && (cls == C_STACK || cls == C_ENG);
                int removed = scalar_state && (fl & (F_PUSH | F_POP | F_PUREMOV)) != 0;
                uint32_t time_slot = (uint32_t)((ea >> 3) * 0x9E3779B1u) >> (32 - STORE_TABLE_BITS);
                int store_known = has_class && store_ea[time_slot] == (ea >> 3) && store_epoch[time_slot] == epoch;
                int store_young = store_known && store_count - store_seq[time_slot] <= 104;
                double out[WORLDS];
                for (int w = 0; w < WORLDS; w += 1)
                {
                    int counterfactual = w & 1;
                    double dispatch = (double)(counterfactual ? n_cf : n_real) / DISPATCH_WIDTH;
                    double inputs = 0.0;
                    unsigned rm = in->rmask & ~(1u << 4);
                    while (rm)
                    {
                        int r = __builtin_ctz(rm);
                        rm &= rm - 1;
                        if (ready[w][r] > inputs)
                        {
                            inputs = ready[w][r];
                        }
                    }
                    if ((fl & F_RFLAGS) && ready[w][FLAGS_REG] > inputs)
                    {
                        inputs = ready[w][FLAGS_REG];
                    }
                    double value = inputs;
                    int free_of_dispatch = counterfactual && removed;
                    if (memory_source)
                    {
                        double memory_value = 0.0;
                        if (counterfactual && scalar_state)
                        {
                            memory_value = store_known ? store_ready[w][time_slot] : 0.0;
                        }
                        else
                        {
                            double address = inputs > dispatch ? inputs : dispatch;
                            if (store_young)
                            {
                                double hit = address + (forward_latency[w] < LOAD_LATENCY ? forward_latency[w] : LOAD_LATENCY);
                                double forwarded = store_ready[w][time_slot] + forward_latency[w];
                                memory_value = hit > forwarded ? hit : forwarded;
                            }
                            else
                            {
                                memory_value = address + LOAD_LATENCY;
                            }
                        }
                        if (free_of_dispatch)
                        {
                            value = memory_value;
                        }
                        else if (memory_value > value)
                        {
                            value = memory_value;
                        }
                    }
                    if (!free_of_dispatch)
                    {
                        if (dispatch > value)
                        {
                            value = dispatch;
                        }
                        value += (double)in->lat;
                    }
                    out[w] = value;
                    if (fl & F_COND)
                    {
                        double flags_ready = ready[w][FLAGS_REG] > dispatch ? ready[w][FLAGS_REG] : dispatch;
                        pending_resolve[w] = flags_ready + 1.0;
                        pending_dispatch[w] = dispatch;
                    }
                    else if (fl & (F_IJMP | F_ICALL))
                    {
                        pending_resolve[w] = value + 1.0;
                        pending_dispatch[w] = dispatch;
                    }
                }
                if (is_store && has_class && !(fl & F_CALL))
                {
                    store_epoch[time_slot] = epoch;
                    for (int w = 0; w < WORLDS; w += 1)
                    {
                        store_ready[w][time_slot] = out[w];
                    }
                }
                if (!(fl & (F_CALL | F_RET | F_PUSH | F_COND | F_JMP)))
                {
                    unsigned wm = in->wmask & ~(1u << 4);
                    while (wm)
                    {
                        int r = __builtin_ctz(wm);
                        wm &= wm - 1;
                        for (int w = 0; w < WORLDS; w += 1)
                        {
                            ready[w][r] = out[w];
                        }
                    }
                    if (fl & F_WFLAGS)
                    {
                        for (int w = 0; w < WORLDS; w += 1)
                        {
                            ready[w][FLAGS_REG] = out[w];
                        }
                    }
                }
                n_real += 1;
                if (removed)
                {
                    s->removed += 1;
                    removed_by_class[cls] += 1;
                }
                else
                {
                    n_cf += 1;
                    total_cf += 1;
                }
                // dependency of the result: the latest load among the memory operand and the register inputs
                if (is_load && (fl & (F_LOAD | F_POP)))
                {
                    src.idx[0] = (int32_t)i;
                    src.t[0] = t;
                    src.ea[0] = ea;
                    src.cls[0] = (uint8_t)cls;
                    src.state[0] = (uint8_t)scalar_state;
                    if (has_class)
                    {
                        uint32_t slot = (uint32_t)((ea >> 3) * 0x9E3779B1u) >> (32 - STORE_TABLE_BITS);
                        uint64_t distance = store_ea[slot] == (ea >> 3) ? store_count - store_seq[slot] : ~0ull;
                        s->fwd[distance <= 16 ? 0 : distance <= 104 ? 1 : 2] += 1;
                        if (cls == C_STACK)
                        {
                            int x = X_UNKNOWN;
                            if (store_ea[slot] == (ea >> 3))
                            {
                                if (store_func[slot] != in->func)
                                {
                                    x = X_OTHER_FUNCTION;
                                }
                                else if ((fl & F_POP) && store_push[slot])
                                {
                                    x = X_POP_OF_PUSH;
                                }
                                else
                                {
                                    x = store_calls[slot] != call_count ? X_SAME_ACROSS_CALL : X_SAME_NO_CALL;
                                }
                            }
                            xload[i][x] += 1;
                        }
                    }
                    // the address register's chain follows
                    Dep* address = 0;
                    if (in->base < 16 && in->base != 4 && dep[in->base].idx[0] >= 0)
                    {
                        address = &dep[in->base];
                    }
                    if (in->index < 16 && dep[in->index].idx[0] >= 0 && (address == 0 || dep[in->index].t[0] > address->t[0]))
                    {
                        address = &dep[in->index];
                    }
                    if (address)
                    {
                        for (int k = 1; k < DEPTH; k += 1)
                        {
                            src.idx[k] = address->idx[k - 1];
                            src.t[k] = address->t[k - 1];
                            src.ea[k] = address->ea[k - 1];
                            src.cls[k] = address->cls[k - 1];
                            src.state[k] = address->state[k - 1];
                        }
                    }
                }
                else
                {
                    unsigned rm = in->rmask & ~(1u << 4);
                    while (rm)
                    {
                        int r = __builtin_ctz(rm);
                        rm &= rm - 1;
                        if (dep[r].idx[0] >= 0 && (src.idx[0] < 0 || dep[r].t[0] > src.t[0]))
                        {
                            src = dep[r];
                        }
                    }
                    if ((fl & F_RFLAGS) && !(fl & F_COND) && flag_dep.idx[0] >= 0 && (src.idx[0] < 0 || flag_dep.t[0] > src.t[0]))
                    {
                        src = flag_dep;
                    }
                }
                if (is_store && has_class)
                {
                    if ((fl & F_STORE) && !(fl & (F_PUSH | F_CALL)))
                    {
                        if (fl & F_LOAD)
                        {
                            s->carried += 1;
                        }
                        else
                        {
                            unsigned dm = in->rmask & ~(1u << 4);
                            int found = 0;
                            while (dm && !found)
                            {
                                int r = __builtin_ctz(dm);
                                dm &= dm - 1;
                                if (dep[r].idx[0] >= 0 && dep[r].ea[0] == ea)
                                {
                                    s->carried += 1;
                                    s->carried_age += t - dep[r].t[0];
                                    found = 1;
                                }
                            }
                        }
                    }
                    uint32_t slot = (uint32_t)((ea >> 3) * 0x9E3779B1u) >> (32 - STORE_TABLE_BITS);
                    store_count += 1;
                    store_ea[slot] = ea >> 3;
                    store_seq[slot] = store_count;
                    store_func[slot] = in->func;
                    store_calls[slot] = call_count;
                    store_push[slot] = (fl & F_PUSH) != 0;
                    call_count += (fl & F_CALL) != 0;
                }
                if (fl & F_COND)
                {
                    pending = i;
                    pending_dep = flag_dep;
                }
                else if (fl & (F_IJMP | F_ICALL))
                {
                    pending = i;
                    pending_dep = src;
                }
                if (!(fl & (F_CALL | F_RET | F_PUSH)))
                {
                    unsigned wm = in->wmask & ~(1u << 4);
                    while (wm)
                    {
                        int r = __builtin_ctz(wm);
                        wm &= wm - 1;
                        dep[r] = src;
                    }
                    if (fl & F_WFLAGS)
                    {
                        flag_dep = src;
                    }
                }
            }
            else
            {
                outside += 1;
            }
            last_rip = rip;
            t += 1;
            if (ptrace(PTRACE_SINGLESTEP, pid, 0, 0) != 0)
            {
                break;
            }
            if (waitpid(pid, &status, __WALL) < 0)
            {
                break;
            }
            if (WIFEXITED(status) || WIFSIGNALED(status))
            {
                running = 0;
            }
            else if (WIFSTOPPED(status) && WSTOPSIG(status) != SIGTRAP)
            {
                fprintf(stderr, "signal %d at step %llu\n", WSTOPSIG(status), (unsigned long long)t);
                running = 0;
            }
        }
        fprintf(stderr, "steps %llu outside %llu rep_iterations %llu exit %d cond %llu cond_mis %llu ind %llu ind_mis %llu stack_top %llx rsp_min %llx\n",
                (unsigned long long)t, (unsigned long long)outside, (unsigned long long)rep_iterations, WIFEXITED(status) ? WEXITSTATUS(status) : -1,
                (unsigned long long)total_cond, (unsigned long long)total_cond_mis, (unsigned long long)total_ind, (unsigned long long)total_ind_mis,
                (unsigned long long)stack_top, (unsigned long long)rsp_min);
        FILE* o = fopen(argv[2], "wb");
        if (o)
        {
            uint64_t header[8] = { ins_count, sizeof(Stat), eng_size, t, total_cond_mis, total_ind_mis, stack_top, rsp_min };
            fwrite(header, 8, 8, o);
            fwrite(stats, sizeof(Stat), ins_count, o);
            fwrite(eng_ld, sizeof(uint32_t), eng_size, o);
            fwrite(eng_st, sizeof(uint32_t), eng_size, o);
            fwrite(age_hist, sizeof(age_hist), 1, o);
            fwrite(age_hist_all, sizeof(age_hist_all), 1, o);
            for (int w = 0; w < WORLDS; w += 1)
            {
                world_time[w] += (double)((w & 1) ? n_cf : n_real) / DISPATCH_WIDTH;
            }
            double model[16] = { world_time[0], world_time[1], world_time[2], world_time[3], world_tail[0], world_tail[1], world_tail[2], world_tail[3],
                                 unattributed_gain[0], unattributed_gain[1], (double)total_cf, (double)removed_by_class[C_STACK], (double)removed_by_class[C_ENG], DISPATCH_WIDTH, LOAD_LATENCY, 0.0 };
            fwrite(model, sizeof(model), 1, o);
            fwrite(xload, sizeof(xload[0]), ins_count, o);
            fprintf(stderr, "model cycles before mispredict penalties: real %.0f cf %.0f (forward 6); real %.0f cf %.0f (forward 1); kept instructions %llu; removed stack %llu engine %llu\n",
                    world_time[0], world_time[1], world_time[2], world_time[3], (unsigned long long)total_cf, (unsigned long long)removed_by_class[C_STACK], (unsigned long long)removed_by_class[C_ENG]);
            fclose(o);
            result = 0;
        }
    }
    else
    {
        fprintf(stderr, "usage: step TABLE OUT ENG_BASE ENG_SIZE RO_LO RO_HI RW_LO RW_HI -- PROGRAM ARGS...\n");
    }
    return result;
}
