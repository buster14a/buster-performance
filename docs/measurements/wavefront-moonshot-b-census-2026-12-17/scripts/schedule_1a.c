// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Moonshot B Sub-Census 1A (#5306): Idealized multi-worker deferred-job scheduler replay
// comparing Prefix release, Parent-Job-End release, First-Call-Site release, and Oracle
// across 1/2/4/8/16 workers, plus multi-caller discovery, duplicate-hint, and provisional-buffer tracking.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Job
{
    uint32_t id;
    uint32_t parent;
    uint32_t tokens;
    uint32_t pass;
    uint32_t ref_kind;
    uint32_t params_lazy;
    uint32_t depth;
    uint64_t ticks;
    uint64_t ref_off;
    uint64_t chain_end;
    uint64_t earliest_start;
    uint64_t earliest_finish;
    uint8_t started;
    uint64_t start;
    uint64_t end;
} Job;

typedef struct Edge
{
    uint32_t caller_idx;
    uint32_t callee_idx;
    uint32_t raw_refs;
    uint64_t ref_off;
    uint32_t next_out;
    uint32_t next_in;
} Edge;

typedef struct SimStats
{
    uint64_t elapsed;
    uint32_t peak_uncommitted;
    uint32_t peak_buffered_done;
    uint64_t peak_buffered_tokens;
    uint64_t dyn_hints_total;
    uint64_t dyn_hints_dup;
    uint64_t dyn_raw_refs_total;
    uint64_t dyn_raw_refs_dup;
} SimStats;

#define MAX_JOBS 8192u
#define MAX_IDS 65536u
#define MAX_EDGES 131072u

static Job jobs[MAX_JOBS];
static uint32_t def_to_serial[MAX_IDS];
static uint32_t n_jobs;

static Edge edges[MAX_EDGES];
static uint32_t out_head[MAX_JOBS];
static uint32_t in_head[MAX_JOBS];
static uint32_t n_edges;

static uint64_t median5(uint64_t v[5])
{
    uint64_t a[5];
    memcpy(a, v, sizeof(a));
    for (uint32_t i = 1u; i < 5u; i += 1u)
    {
        for (uint32_t j = i; j > 0u && a[j] < a[j - 1u]; j -= 1u)
        {
            uint64_t tmp = a[j];
            a[j] = a[j - 1u];
            a[j - 1u] = tmp;
        }
    }
    return a[2];
}

// mode:
// 0 = Prefix release (wait for parent's full serial prefix)
// 1 = Parent job-end release
// 2 = First call-site release inside discovering parent
// 3 = Oracle (all emitted jobs ready at t=0)
// 4 = Multi-caller call-site release (any caller referencing callee releases it at caller.start + edge.ref_off)
static SimStats simulate(uint32_t cores, uint32_t mode)
{
    SimStats st;
    memset(&st, 0, sizeof(st));
    uint64_t now = 0u;
    uint32_t prefix = 0u;
    uint32_t completed = 0u;

    static uint8_t discovered[MAX_JOBS];
    static uint8_t edge_fired[MAX_EDGES];

    for (uint32_t j = 1u; j <= n_jobs; j += 1u)
    {
        jobs[j].started = 0u;
        jobs[j].start = 0u;
        jobs[j].end = 0u;
        discovered[j] = (jobs[j].parent == 0u) ? 1u : 0u;
    }
    for (uint32_t e = 1u; e <= n_edges; e += 1u)
    {
        edge_fired[e] = 0u;
    }

    while (completed < n_jobs)
    {
        while (prefix < n_jobs && jobs[prefix + 1u].started && jobs[prefix + 1u].end <= now)
        {
            prefix += 1u;
        }

        // Track dynamic hint arrivals on loaded edge graph for modes 1, 2, 4
        if (n_edges > 0u && (mode == 1u || mode == 2u || mode == 4u))
        {
            for (uint32_t j = 1u; j <= n_jobs; j += 1u)
            {
                if (!jobs[j].started) continue;
                const int job_done = jobs[j].end <= now;
                for (uint32_t e = out_head[j]; e != 0u; e = edges[e].next_out)
                {
                    if (edge_fired[e]) continue;
                    const uint64_t fire_t = (mode == 1u) ? jobs[j].end : (jobs[j].start + edges[e].ref_off);
                    if ((mode == 1u && job_done) || (mode != 1u && fire_t <= now))
                    {
                        edge_fired[e] = 1u;
                        const uint32_t c = edges[e].callee_idx;
                        st.dyn_hints_total += 1u;
                        st.dyn_raw_refs_total += edges[e].raw_refs;
                        if (discovered[c])
                        {
                            st.dyn_hints_dup += 1u;
                            st.dyn_raw_refs_dup += edges[e].raw_refs;
                        }
                        else
                        {
                            discovered[c] = 1u;
                            st.dyn_raw_refs_dup += (edges[e].raw_refs > 0u) ? (edges[e].raw_refs - 1u) : 0u;
                        }
                    }
                }
            }
        }

        uint32_t busy = 0u;
        uint32_t buffered_done = 0u;
        uint64_t buffered_tokens = 0u;
        uint32_t uncommitted = 0u;
        uint64_t next = UINT64_MAX;
        completed = 0u;

        for (uint32_t j = 1u; j <= n_jobs; j += 1u)
        {
            if (jobs[j].started)
            {
                if (jobs[j].end > now)
                {
                    busy += 1u;
                    if (j > prefix) uncommitted += 1u;
                    if (jobs[j].end < next) next = jobs[j].end;
                }
                else
                {
                    completed += 1u;
                    if (j > prefix)
                    {
                        uncommitted += 1u;
                        buffered_done += 1u;
                        buffered_tokens += jobs[j].tokens;
                    }
                }
            }
        }
        if (uncommitted > st.peak_uncommitted) st.peak_uncommitted = uncommitted;
        if (buffered_done > st.peak_buffered_done) st.peak_buffered_done = buffered_done;
        if (buffered_tokens > st.peak_buffered_tokens) st.peak_buffered_tokens = buffered_tokens;

        while (busy < cores && completed + busy < n_jobs)
        {
            uint32_t best = 0u;
            for (uint32_t j = 1u; j <= n_jobs; j += 1u)
            {
                if (jobs[j].started) continue;
                const uint32_t p = jobs[j].parent;
                int ready = 0;
                if (mode == 0u)
                {
                    ready = (p <= prefix);
                }
                else if (mode == 1u)
                {
                    ready = (p == 0u) || (jobs[p].started && jobs[p].end <= now);
                }
                else if (mode == 2u)
                {
                    ready = (p == 0u) || (jobs[p].started && (jobs[p].start + jobs[j].ref_off) <= now);
                }
                else if (mode == 3u)
                {
                    ready = 1;
                }
                else if (mode == 4u)
                {
                    ready = (p == 0u) || discovered[j] ||
                            (jobs[p].started && (jobs[p].start + jobs[j].ref_off) <= now);
                }
                if (ready)
                {
                    if (best == 0u || jobs[j].tokens > jobs[best].tokens)
                    {
                        best = j;
                    }
                }
            }
            if (best == 0u) break;
            jobs[best].started = 1u;
            jobs[best].start = now;
            jobs[best].end = now + jobs[best].ticks;
            if (jobs[best].end < next) next = jobs[best].end;
            busy += 1u;
            if (best > prefix)
            {
                uncommitted += 1u;
                if (uncommitted > st.peak_uncommitted) st.peak_uncommitted = uncommitted;
            }
            // If best has zero-offset outgoing hints, fire them immediately so another free core can pick them up at `now`.
            if (n_edges > 0u && (mode == 2u || mode == 4u))
            {
                for (uint32_t e = out_head[best]; e != 0u; e = edges[e].next_out)
                {
                    if (!edge_fired[e] && edges[e].ref_off == 0u)
                    {
                        edge_fired[e] = 1u;
                        const uint32_t c = edges[e].callee_idx;
                        st.dyn_hints_total += 1u;
                        st.dyn_raw_refs_total += edges[e].raw_refs;
                        if (discovered[c])
                        {
                            st.dyn_hints_dup += 1u;
                            st.dyn_raw_refs_dup += edges[e].raw_refs;
                        }
                        else
                        {
                            discovered[c] = 1u;
                            st.dyn_raw_refs_dup += (edges[e].raw_refs > 0u) ? (edges[e].raw_refs - 1u) : 0u;
                        }
                    }
                }
            }
        }

        // Advance `next` to include pending call-site release events from currently running parents
        if (mode == 2u)
        {
            for (uint32_t j = 1u; j <= n_jobs; j += 1u)
            {
                if (!jobs[j].started && jobs[j].parent != 0u)
                {
                    const uint32_t p = jobs[j].parent;
                    if (jobs[p].started)
                    {
                        const uint64_t rel_t = jobs[p].start + jobs[j].ref_off;
                        if (rel_t > now && rel_t < next) next = rel_t;
                    }
                }
            }
        }
        else if (mode == 4u)
        {
            for (uint32_t j = 1u; j <= n_jobs; j += 1u)
            {
                if (jobs[j].started && jobs[j].end > now)
                {
                    for (uint32_t e = out_head[j]; e != 0u; e = edges[e].next_out)
                    {
                        if (!edge_fired[e])
                        {
                            const uint64_t rel_t = jobs[j].start + edges[e].ref_off;
                            if (rel_t > now && rel_t < next) next = rel_t;
                        }
                    }
                }
            }
            for (uint32_t j = 1u; j <= n_jobs; j += 1u)
            {
                if (!jobs[j].started && jobs[j].parent != 0u)
                {
                    const uint32_t p = jobs[j].parent;
                    if (jobs[p].started)
                    {
                        const uint64_t rel_t = jobs[p].start + jobs[j].ref_off;
                        if (rel_t > now && rel_t < next) next = rel_t;
                    }
                }
            }
        }

        if (completed < n_jobs)
        {
            assert(next > now && next < UINT64_MAX);
            now = next;
        }
    }
    st.elapsed = now;
    return st;
}

static void load_edges_for(const char* edge_path, const char* workload)
{
    n_edges = 0u;
    memset(out_head, 0, sizeof(out_head));
    memset(in_head, 0, sizeof(in_head));
    if (edge_path == NULL) return;
    FILE* f = fopen(edge_path, "r");
    if (f == NULL) return;
    char line[256];
    if (fgets(line, sizeof(line), f) == NULL)
    {
        fclose(f);
        return;
    }
    while (fgets(line, sizeof(line), f) != NULL)
    {
        char wname[32];
        uint32_t caller_def = 0u;
        uint32_t callee_def = 0u;
        uint32_t raw_refs = 0u;
        uint64_t audit_off = 0u;
        uint64_t audit_dur = 0u;
        uint32_t ref_kind = 0u;
        int got = sscanf(line, "%31s %u %u %u %llu %llu %u",
                         wname, &caller_def, &callee_def, &raw_refs,
                         (unsigned long long*)&audit_off, (unsigned long long*)&audit_dur, &ref_kind);
        if (got < 6 || strcmp(wname, workload) != 0) continue;
        if (caller_def >= MAX_IDS || callee_def >= MAX_IDS) continue;
        const uint32_t ci = def_to_serial[caller_def];
        const uint32_t di = def_to_serial[callee_def];
        if (ci == 0u || di == 0u || ci == di) continue;
        assert(n_edges + 1u < MAX_EDGES);
        const uint32_t ei = ++n_edges;
        uint64_t scaled_off = 0u;
        if (jobs[di].parent == ci)
        {
            scaled_off = jobs[di].ref_off;
        }
        else if (audit_dur > 0u)
        {
            double frac = (double)audit_off / (double)audit_dur;
            if (frac < 0.0) frac = 0.0;
            if (frac > 1.0) frac = 1.0;
            scaled_off = (uint64_t)(frac * (double)jobs[ci].ticks);
        }
        if (scaled_off > jobs[ci].ticks) scaled_off = jobs[ci].ticks;
        edges[ei] = (Edge){
            .caller_idx = ci,
            .callee_idx = di,
            .raw_refs = raw_refs,
            .ref_off = scaled_off,
            .next_out = out_head[ci],
            .next_in = in_head[di],
        };
        out_head[ci] = ei;
        in_head[di] = ei;
    }
    fclose(f);
}

static void report_workload(const char* name, const char* edge_path)
{
    load_edges_for(edge_path, name);
    uint32_t roots = 0u;
    uint32_t depth_max = 0u;
    uint64_t largest = 0u;
    uint64_t serial = 0u;
    uint64_t root_ticks = 0u;
    uint32_t top_end = 0u;
    uint32_t top_cs = 0u;
    uint32_t call_disc = 0u;
    uint32_t addr_disc = 0u;
    uint32_t other_disc = 0u;
    double sum_frac = 0.0;
    uint32_t n_nonroot = 0u;

    for (uint32_t i = 1u; i <= n_jobs; i += 1u)
    {
        const uint32_t p = jobs[i].parent;
        if (p == 0u)
        {
            jobs[i].depth = 1u;
            jobs[i].chain_end = jobs[i].ticks;
            jobs[i].earliest_start = 0u;
            jobs[i].earliest_finish = jobs[i].ticks;
            roots += 1u;
            root_ticks += jobs[i].ticks;
        }
        else
        {
            if (jobs[i].ref_off > jobs[p].ticks) jobs[i].ref_off = jobs[p].ticks;
            jobs[i].depth = jobs[p].depth + 1u;
            jobs[i].chain_end = jobs[p].chain_end + jobs[i].ticks;
            jobs[i].earliest_start = jobs[p].earliest_start + jobs[i].ref_off;
            jobs[i].earliest_finish = jobs[i].earliest_start + jobs[i].ticks;
            n_nonroot += 1u;
            if (jobs[p].ticks > 0u) sum_frac += (double)jobs[i].ref_off / (double)jobs[p].ticks;
            if (jobs[i].ref_kind == 1u) call_disc += 1u;
            else if (jobs[i].ref_kind == 2u) addr_disc += 1u;
            else other_disc += 1u;
        }
        serial += jobs[i].ticks;
        if (jobs[i].ticks > largest) largest = jobs[i].ticks;
        if (jobs[i].depth > depth_max) depth_max = jobs[i].depth;
        if (top_end == 0u || jobs[i].chain_end > jobs[top_end].chain_end) top_end = i;
        if (top_cs == 0u || jobs[i].earliest_finish > jobs[top_cs].earliest_finish) top_cs = i;
    }

    const double end_share = 100.0 * (double)jobs[top_end].chain_end / (double)serial;
    const double cs_share = 100.0 * (double)jobs[top_cs].earliest_finish / (double)serial;
    const double max_job_share = 100.0 * (double)largest / (double)serial;
    const double mean_frac = n_nonroot > 0u ? (100.0 * sum_frac / (double)n_nonroot) : 0.0;

    printf("================ %s ================\n", name);
    printf("jobs=%u roots=%u (root_ticks=%llu, %.2f%%) non_roots=%u (call=%u addr=%u other=%u) sum=%llu max_job=%llu (%.2f%%, %.2fx) depth=%u mean_ref_off=%.1f%%\n",
           n_jobs, roots, (unsigned long long)root_ticks, 100.0 * (double)root_ticks / (double)serial,
           n_nonroot, call_disc, addr_disc, other_disc,
           (unsigned long long)serial, (unsigned long long)largest, max_job_share, (double)serial / (double)largest,
           depth_max, mean_frac);
    printf("job_end_chain=%llu (%.2f%%, bound=%.2fx) leaf_first:",
           (unsigned long long)jobs[top_end].chain_end, end_share, (double)serial / (double)jobs[top_end].chain_end);
    for (uint32_t j = top_end; j != 0u; j = jobs[j].parent)
    {
        printf(" %u:%llu", jobs[j].id, (unsigned long long)jobs[j].ticks);
    }
    printf("\n");
    printf("callsite_chain=%llu (%.2f%%, bound=%.2fx) leaf_first(id:ticks@ref_off):",
           (unsigned long long)jobs[top_cs].earliest_finish, cs_share, (double)serial / (double)jobs[top_cs].earliest_finish);
    for (uint32_t j = top_cs; j != 0u; j = jobs[j].parent)
    {
        printf(" %u:%llu@%llu", jobs[j].id, (unsigned long long)jobs[j].ticks, (unsigned long long)jobs[j].ref_off);
    }
    printf("\n");

    if (n_edges > 0u)
    {
        uint64_t total_raw = 0u;
        for (uint32_t e = 1u; e <= n_edges; e += 1u) total_raw += edges[e].raw_refs;
        printf("edges_loaded=%u total_raw_refs=%llu intra_job_dups=%llu inter_job_static_dups=%llu\n",
               n_edges, (unsigned long long)total_raw,
               (unsigned long long)(total_raw - n_edges),
               (unsigned long long)(n_edges > n_nonroot ? (n_edges - n_nonroot) : 0u));
    }

    const uint32_t core_list[5] = { 1u, 2u, 4u, 8u, 16u };
    const char* mode_names[5] = { "prefix", "job_end", "callsite", "oracle", "multi_cs" };
    const uint32_t max_mode = (n_edges > 0u) ? 4u : 3u;
    printf("workers  mode      elapsed      speedup  peak_uncomm  peak_buf_done  peak_buf_toks  dyn_hints(dup)  dyn_raw_refs(dup)\n");
    for (uint32_t ci = 0u; ci < 5u; ci += 1u)
    {
        const uint32_t c = core_list[ci];
        for (uint32_t m = 0u; m <= max_mode; m += 1u)
        {
            const SimStats s = simulate(c, m);
            printf("%-7u  %-8s  %-11llu  %6.3fx  %-11u  %-13u  %-13llu  %llu(%llu)  %llu(%llu)\n",
                   c, mode_names[m], (unsigned long long)s.elapsed, (double)serial / (double)s.elapsed,
                   s.peak_uncommitted, s.peak_buffered_done, (unsigned long long)s.peak_buffered_tokens,
                   (unsigned long long)s.dyn_hints_total, (unsigned long long)s.dyn_hints_dup,
                   (unsigned long long)s.dyn_raw_refs_total, (unsigned long long)s.dyn_raw_refs_dup);
        }
    }
}

int main(int argc, char** argv)
{
    int exit_code = 0;
    const char* edge_path = (argc >= 2) ? argv[1] : NULL;
    char line[512];
    char current[32] = {0};

    if (fgets(line, sizeof(line), stdin) == NULL)
    {
        exit_code = 1;
    }
    else
    {
        while (fgets(line, sizeof(line), stdin) != NULL)
        {
            char name[32];
            uint32_t id = 0u, parent = 0u, tokens = 0u, pass = 0u, ref_kind = 0u, params_lazy = 0u;
            uint64_t t[5] = {0};
            uint64_t off[5] = {0};
            int fields = sscanf(line, "%31s %u %u %u %u %u %u %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu",
                                name, &id, &parent, &tokens, &pass, &ref_kind, &params_lazy,
                                (unsigned long long*)&t[0], (unsigned long long*)&t[1], (unsigned long long*)&t[2],
                                (unsigned long long*)&t[3], (unsigned long long*)&t[4],
                                (unsigned long long*)&off[0], (unsigned long long*)&off[1], (unsigned long long*)&off[2],
                                (unsigned long long*)&off[3], (unsigned long long*)&off[4]);
            if (fields != 17)
            {
                // Fallback for GPT-6 10-column unity.tsv (no ref_off -> ref_off = parent.ticks)
                fields = sscanf(line, "%31s %u %u %u %u %llu %llu %llu %llu %llu",
                                name, &id, &parent, &tokens, &pass,
                                (unsigned long long*)&t[0], (unsigned long long*)&t[1], (unsigned long long*)&t[2],
                                (unsigned long long*)&t[3], (unsigned long long*)&t[4]);
                assert(fields == 10);
                ref_kind = 0u;
                params_lazy = 0u;
                for (uint32_t k = 0u; k < 5u; k += 1u) off[k] = UINT64_MAX;
            }
            assert(id > 0u && id < MAX_IDS && parent < MAX_IDS && tokens > 0u && pass > 0u);
            if (strcmp(current, name) != 0)
            {
                if (n_jobs > 0u) report_workload(current, edge_path);
                n_jobs = 0u;
                memset(def_to_serial, 0, sizeof(def_to_serial));
                strncpy(current, name, sizeof(current) - 1u);
                current[sizeof(current) - 1u] = '\0';
            }
            assert(def_to_serial[id] == 0u && (parent == 0u || def_to_serial[parent] != 0u) && n_jobs + 1u < MAX_JOBS);
            const uint32_t si = ++n_jobs;
            def_to_serial[id] = si;
            const uint32_t pi = def_to_serial[parent];
            const uint64_t med_t = median5(t);
            const uint64_t med_off = (off[0] == UINT64_MAX) ? (pi != 0u ? jobs[pi].ticks : 0u) : median5(off);
            jobs[si] = (Job){
                .id = id,
                .parent = pi,
                .tokens = tokens,
                .pass = pass,
                .ref_kind = ref_kind,
                .params_lazy = params_lazy,
                .ticks = med_t,
                .ref_off = med_off,
            };
        }
        if (n_jobs > 0u) report_workload(current, edge_path);
    }
    return exit_code;
}
