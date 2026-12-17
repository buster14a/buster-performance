// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// replay_5307.c: Offline GNU Make build-graph batch-size replay simulator for buster#5307.
// Replays real clean and incremental DAGs for musl (1,336 units) and Lua (33 units),
// respecting generated-header dependencies, effective compiler-flag cohorts, target, CWD,
// and environment. Groups ONLY ready compiles with identical effective options under
// readiness windows W in {1, 4, 16, 64, all}.
//
// Input TSV format (one node per line, '#' comments ignored):
//   NODE <id> <kind:GEN|CC> <cohort> <duration_us> <src_path> <obj_path>
//   EDGE <from_id> <to_id>
//   INCR <edit_label> <changed_count> <node_id_1> <node_id_2> ...
//
// Usage: replay_5307 <graph.tsv> <spawn_overhead_us> <per_unit_batch_us> <manifest_per_batch_us> <manifest_per_unit_us> <depfile_per_unit_us> <llvm_ar_us> <gnu_ar_us> <server_client_us>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NODES 4096
#define MAX_EDGES 16384
#define MAX_COHORTS 32
#define MAX_INCR 128

typedef struct Node
{
    int id;
    int is_cc;
    char cohort[64];
    int cohort_idx;
    double dur_us;
    char src[256];
    char obj[256];
    int indeg_orig;
    int out_head;
} Node;

typedef struct Edge
{
    int to;
    int next;
} Edge;

typedef struct IncrCase
{
    char label[128];
    int count;
    int nodes[MAX_NODES];
} IncrCase;

typedef struct CostModel
{
    double spawn_us;
    double unit_batch_us;
    double man_batch_us;
    double man_unit_us;
    double dep_unit_us;
    double llvm_ar_us;
    double gnu_ar_us;
    double server_client_us;
} CostModel;

static Node g_nodes[MAX_NODES];
static int g_node_count = 0;
static Edge g_edges[MAX_EDGES];
static int g_edge_count = 0;
static char g_cohorts[MAX_COHORTS][64];
static int g_cohort_count = 0;
static IncrCase g_incr[MAX_INCR];
static int g_incr_count = 0;

static int get_cohort_idx(const char* name)
{
    int found = -1;
    for (int i = 0; i < g_cohort_count; i += 1)
    {
        if (strcmp(g_cohorts[i], name) == 0)
        {
            found = i;
            break;
        }
    }
    if (found < 0 && g_cohort_count < MAX_COHORTS)
    {
        strncpy(g_cohorts[g_cohort_count], name, 63);
        g_cohorts[g_cohort_count][63] = '\0';
        found = g_cohort_count++;
    }
    return found;
}

static int find_node_by_id(int id)
{
    int idx = -1;
    for (int i = 0; i < g_node_count; i += 1)
    {
        if (g_nodes[i].id == id)
        {
            idx = i;
            break;
        }
    }
    return idx;
}

static int load_graph(const char* path)
{
    int rc = 1;
    FILE* f = fopen(path, "r");
    if (f != NULL)
    {
        char line[65536];
        while (fgets(line, (int)sizeof(line), f) != NULL)
        {
            if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
            if (strncmp(line, "NODE\t", 5) == 0)
            {
                if (g_node_count < MAX_NODES)
                {
                    Node* nd = &g_nodes[g_node_count];
                    char kind[16];
                    int parsed = sscanf(line + 5, "%d\t%15s\t%63s\t%lf\t%255s\t%255s",
                                        &nd->id, kind, nd->cohort, &nd->dur_us, nd->src, nd->obj);
                    if (parsed == 6)
                    {
                        nd->is_cc = (strcmp(kind, "CC") == 0);
                        nd->cohort_idx = nd->is_cc ? get_cohort_idx(nd->cohort) : -1;
                        nd->indeg_orig = 0;
                        nd->out_head = -1;
                        g_node_count += 1;
                    }
                }
            }
            else if (strncmp(line, "EDGE\t", 5) == 0)
            {
                int u_id = 0, v_id = 0;
                if (sscanf(line + 5, "%d\t%d", &u_id, &v_id) == 2)
                {
                    int u = find_node_by_id(u_id);
                    int v = find_node_by_id(v_id);
                    if (u >= 0 && v >= 0 && g_edge_count < MAX_EDGES)
                    {
                        g_edges[g_edge_count].to = v;
                        g_edges[g_edge_count].next = g_nodes[u].out_head;
                        g_nodes[u].out_head = g_edge_count++;
                        g_nodes[v].indeg_orig += 1;
                    }
                }
            }
            else if (strncmp(line, "INCR\t", 5) == 0)
            {
                if (g_incr_count < MAX_INCR)
                {
                    IncrCase* ic = &g_incr[g_incr_count];
                    char* tok = strtok(line + 5, "\t \r\n");
                    if (tok != NULL)
                    {
                        strncpy(ic->label, tok, 127);
                        ic->label[127] = '\0';
                        ic->count = 0;
                        while ((tok = strtok(NULL, "\t \r\n")) != NULL)
                        {
                            int nid = atoi(tok);
                            int idx = find_node_by_id(nid);
                            if (idx >= 0 && ic->count < MAX_NODES)
                            {
                                ic->nodes[ic->count++] = idx;
                            }
                        }
                        g_incr_count += 1;
                    }
                }
            }
        }
        fclose(f);
        rc = 0;
    }
    return rc;
}

static int cmp_int(const void* a, const void* b)
{
    return (*(const int*)a > *(const int*)b) - (*(const int*)a < *(const int*)b);
}

static void simulate_subset(const char* scenario, const int* active_mask, int window_w, const CostModel* cm)
{
    int indeg[MAX_NODES];
    int done[MAX_NODES];
    double ready_at[MAX_NODES];
    int batch_sizes[MAX_NODES];
    int n_batches = 0;
    int total_cc = 0;
    int total_gen = 0;
    double t_now = 0.0;
    double gen_time_us = 0.0;
    double cc_compile_us = 0.0;
    double man_us = 0.0;
    double dep_us = 0.0;
    double wait_us = 0.0;

    for (int i = 0; i < g_node_count; i += 1)
    {
        done[i] = active_mask[i] ? 0 : 1;
        indeg[i] = 0;
        ready_at[i] = 0.0;
        if (active_mask[i])
        {
            if (g_nodes[i].is_cc) total_cc += 1;
            else total_gen += 1;
        }
    }
    for (int u = 0; u < g_node_count; u += 1)
    {
        if (!active_mask[u]) continue;
        for (int e = g_nodes[u].out_head; e >= 0; e = g_edges[e].next)
        {
            int v = g_edges[e].to;
            if (active_mask[v]) indeg[v] += 1;
        }
    }

    int remaining = total_cc + total_gen;
    while (remaining > 0)
    {
        // First dispatch all ready GEN nodes in topological order (respecting DAG order)
        int ran_gen = 0;
        for (int i = 0; i < g_node_count; i += 1)
        {
            if (!done[i] && !g_nodes[i].is_cc && indeg[i] == 0)
            {
                if (ready_at[i] > t_now)
                {
                    wait_us += ready_at[i] - t_now;
                    t_now = ready_at[i];
                }
                t_now += g_nodes[i].dur_us;
                gen_time_us += g_nodes[i].dur_us;
                done[i] = 1;
                remaining -= 1;
                ran_gen = 1;
                for (int e = g_nodes[i].out_head; e >= 0; e = g_edges[e].next)
                {
                    int v = g_edges[e].to;
                    if (!done[v])
                    {
                        indeg[v] -= 1;
                        if (t_now > ready_at[v]) ready_at[v] = t_now;
                    }
                }
            }
        }
        if (ran_gen) continue;

        // Pick the ready CC cohort with the largest currently ready queue (ties by cohort_idx)
        int best_cohort = -1;
        int best_count = 0;
        for (int c = 0; c < g_cohort_count; c += 1)
        {
            int cnt = 0;
            for (int i = 0; i < g_node_count; i += 1)
            {
                if (!done[i] && g_nodes[i].is_cc && g_nodes[i].cohort_idx == c && indeg[i] == 0)
                {
                    cnt += 1;
                }
            }
            if (cnt > best_count)
            {
                best_count = cnt;
                best_cohort = c;
            }
        }
        if (best_cohort < 0)
        {
            fprintf(stderr, "ERROR: cycle detected in DAG (%s), remaining=%d\n", scenario, remaining);
            break;
        }

        int take = (window_w <= 0 || best_count < window_w) ? best_count : window_w;
        int taken = 0;
        double max_ready = t_now;
        for (int i = 0; i < g_node_count && taken < take; i += 1)
        {
            if (!done[i] && g_nodes[i].is_cc && g_nodes[i].cohort_idx == best_cohort && indeg[i] == 0)
            {
                if (ready_at[i] > max_ready) max_ready = ready_at[i];
                done[i] = 1;
                remaining -= 1;
                taken += 1;
                for (int e = g_nodes[i].out_head; e >= 0; e = g_edges[e].next)
                {
                    int v = g_edges[e].to;
                    if (!done[v]) indeg[v] -= 1;
                }
            }
        }
        if (max_ready > t_now)
        {
            wait_us += max_ready - t_now;
            t_now = max_ready;
        }
        double b_man = (window_w == 1) ? 0.0 : (cm->man_batch_us + cm->man_unit_us * taken);
        double b_dep = cm->dep_unit_us * taken;
        double b_cc = cm->spawn_us + cm->unit_batch_us * taken;
        double b_tot = b_man + b_cc + b_dep;
        t_now += b_tot;
        cc_compile_us += b_cc;
        man_us += b_man;
        dep_us += b_dep;
        batch_sizes[n_batches++] = taken;
    }

    qsort(batch_sizes, (size_t)n_batches, sizeof(int), cmp_int);
    int b_min = n_batches > 0 ? batch_sizes[0] : 0;
    int b_med = n_batches > 0 ? batch_sizes[n_batches / 2] : 0;
    int b_p90 = n_batches > 0 ? batch_sizes[(n_batches * 9) / 10] : 0;
    int b_max = n_batches > 0 ? batch_sizes[n_batches - 1] : 0;
    int hist_1 = 0, hist_2_4 = 0, hist_5_16 = 0, hist_17_64 = 0, hist_65_plus = 0;
    for (int i = 0; i < n_batches; i += 1)
    {
        int s = batch_sizes[i];
        if (s == 1) hist_1 += 1;
        else if (s <= 4) hist_2_4 += 1;
        else if (s <= 16) hist_5_16 += 1;
        else if (s <= 64) hist_17_64 += 1;
        else hist_65_plus += 1;
    }

    double per_edge_cc_ms = (total_cc * (cm->spawn_us + cm->unit_batch_us) + total_cc * cm->dep_unit_us + gen_time_us) / 1000.0;
    double batch_tot_ms = (gen_time_us + cc_compile_us + man_us + dep_us) / 1000.0;
    double speedup = batch_tot_ms > 0.0 ? per_edge_cc_ms / batch_tot_ms : 0.0;
    double server_5249_ms = (gen_time_us + total_cc * (cm->server_client_us + cm->unit_batch_us + cm->dep_unit_us)) / 1000.0;

    char wlabel[16];
    if (window_w <= 0) strcpy(wlabel, "all");
    else snprintf(wlabel, sizeof(wlabel), "%d", window_w);

    printf("%s\t%s\t%d\t%d\t%.1f%%\t%d/%d/%d/%d\t%d,%d,%d,%d,%d\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.2fx\t%.3f\n",
           scenario,
           wlabel,
           total_cc,
           n_batches,
           total_cc > 0 ? 100.0 * (1.0 - (double)n_batches / (double)total_cc) : 0.0,
           b_min, b_med, b_p90, b_max,
           hist_1, hist_2_4, hist_5_16, hist_17_64, hist_65_plus,
           wait_us / 1000.0,
           gen_time_us / 1000.0,
           man_us / 1000.0,
           dep_us / 1000.0,
           batch_tot_ms,
           speedup,
           server_5249_ms);
}

int main(int argc, char** argv)
{
    int rc = 1;
    if (argc >= 10)
    {
        const char* graph_path = argv[1];
        CostModel cm;
        cm.spawn_us = atof(argv[2]);
        cm.unit_batch_us = atof(argv[3]);
        cm.man_batch_us = atof(argv[4]);
        cm.man_unit_us = atof(argv[5]);
        cm.dep_unit_us = atof(argv[6]);
        cm.llvm_ar_us = atof(argv[7]);
        cm.gnu_ar_us = atof(argv[8]);
        cm.server_client_us = atof(argv[9]);
        if (load_graph(graph_path) == 0)
        {
            printf("scenario\tW\tunits\tspawns\tspawn_cut\tbatch_min/med/p90/max\thist_1,2-4,5-16,17-64,65+\twait_ms\tgen_ms\tman_ms\tdep_ms\tproj_total_ms\tspeedup_vs_W1\tserver_5249_ms\n");
            int all_mask[MAX_NODES];
            for (int i = 0; i < g_node_count; i += 1) all_mask[i] = 1;
            const int windows[5] = { 1, 4, 16, 64, 0 };
            for (int wi = 0; wi < 5; wi += 1)
            {
                simulate_subset("clean", all_mask, windows[wi], &cm);
            }
            for (int ic = 0; ic < g_incr_count; ic += 1)
            {
                int mask[MAX_NODES];
                memset(mask, 0, sizeof(mask));
                for (int k = 0; k < g_incr[ic].count; k += 1) mask[g_incr[ic].nodes[k]] = 1;
                for (int wi = 0; wi < 5; wi += 1)
                {
                    simulate_subset(g_incr[ic].label, mask, windows[wi], &cm);
                }
            }
            rc = 0;
        }
    }
    return rc;
}
