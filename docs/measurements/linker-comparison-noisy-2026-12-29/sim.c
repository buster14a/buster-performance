// Draws linker comparisons from recorded cells and judges them with wf_bench's own functions, look by look.
//   sim POOL.txt DRAWS LOOKS QUIET SHORT LONG LEAST [verbose]
// POOL.txt: "equal|real DIRECTORY" a line. LOOKS: 4,6,8. QUIET, SHORT, LONG: seconds of a cell for three kinds of rows.
#define _GNU_SOURCE
#include <sys/mman.h>
#define main wfb_main
#include "bench.c"
#undef main
#define MOST_CELLS 128
typedef struct { double (*times)[BUSTER_LINKER_RUNS]; uint32_t rounds; double middle; } Cell;
static Cell cells[BUSTER_LINKER_ROWS][MOST_CELLS]; static uint32_t cell_count[BUSTER_LINKER_ROWS]; static double rounds_a_second[BUSTER_LINKER_ROWS];
static const char* const quiet_rows[] = { "buster_self-one", "synth_g-one", "synth_o-one", "synthcpp_o-one", "synthcpp_g-one", "raddbg-one" };
static double overhead(uint32_t row)
{
    static const struct { const char* name; double s; } known[] = {{"constant-buster_self",2.8},{"fde-buster_self",1.9},{"fde-synth_o",.9},{"grown-buster_self",3.5},{"grown-synth_o",3.2},{"grown-synthcpp_g",6},{"letter-buster_self",1.4},{"letter-synth_o",.8},{"letter-synthcpp_g",3.2},{"shared-buster_self",2.8},{"shared-synth_o",2.6},{"shared-synthcpp_g",5.5},{"text-buster_self",1.6},{"text-synth_o",.6},{"text-synthcpp_g",3.0}};
    double s = .3; for (size_t i = 0; i < sizeof(known)/sizeof(known[0]); i++) if (!strcmp(known[i].name, linker_row_name(row))) s = known[i].s;
    return s;
}
static double middle(const LinkerRow* row, uint32_t first, uint32_t end) { return log(linker_rounds(row, LINKER_HEAD, first, end).middle); }
static void load(const char* directory, bool equal)
{
    LinkerSettings settings = { .only = "all" };
    for (uint32_t which = 0; which < BUSTER_LINKER_ROWS; which++)
    {
        if (linker_is_relink(which) && (linker_row_edit(which)->nowhere & (1u << linker_row_edited(which)))) continue;
        LinkerRow* row = calloc(1, sizeof(*row)); uint32_t n = 0; double mids[BUSTER_LINKER_TRIES];
        for (uint32_t attempt = 0; attempt < BUSTER_LINKER_TRIES; attempt++)
        {
            LinkerCell cell = { .row = which, .attempt = attempt };
            const char* last = wfb_corpora_ask(wfb_text("tail -n 1 '%s/raw/%s.raw' 2>/dev/null", directory, linker_cell_name(cell)));
            char id[32], in[32]; if (sscanf(last, "complete linker=%16s inputs=%16s", id, in) != 2) continue;
            settings.identity = wfb_text("%s", id); settings.linked = wfb_text("%s", in);
            const uint32_t first = row->rounds;
            if (!linker_read(row, directory, &settings, cell)) { fprintf(stderr, "unread %s %s\n", directory, linker_cell_name(cell)); continue; }
            mids[n] = middle(row, first, row->rounds); row->ends[n++] = row->rounds;
        }
        if (n >= 4)
        {
            double mean = 0; for (uint32_t i = 0; i < n; i++) mean += mids[i] / n;
            const double grow = equal ? 1 : sqrt((double)n / (n - 1));
            for (uint32_t i = 0; i < n; i++)
            {
                const uint32_t first = i ? row->ends[i - 1] : 0, rounds = row->ends[i] - first; const double shift = equal ? 0 : -mean + (grow - 1) * (mids[i] - mean);
                Cell* c = &cells[which][cell_count[which]++]; c->rounds = rounds; c->middle = mids[i] + shift; c->times = malloc(rounds * sizeof(*c->times));
                const uint32_t runs = BUSTER_LINKER_ARMS * row->places;
                for (uint32_t r = 0; r < rounds; r++) for (uint32_t run = 0; run < runs; run++) c->times[r][run] = row->times[run][first + r] * (run / row->places % 2 ? exp(shift) : 1);
            }
        }
        free(row);
    }
}
static uint64_t seed;
static uint32_t below(uint32_t n) { return linker_below(&seed, n); }
// Made-up cells of two equal builds: each arm's round has normal noise and now and then a long outlier, and each hold favours one build a little.
static double normal(uint64_t* s) { const double u = (linker_below(s, 1000000) + .5) / 1e6, v = linker_below(s, 1000000) / 1e6; return sqrt(-2 * log(u)) * cos(6.283185307 * v); }
static void make(uint32_t count, uint32_t rounds, double noise, double outlier, double hold, uint64_t s)
{
    for (uint32_t which = 0; which < BUSTER_LINKER_ROWS; which++) if (!strcmp(linker_row_name(which), getenv("ROW")))
    {
        const uint32_t places = linker_is_relink(which) ? 1 : BUSTER_LINKER_PLACES; cell_count[which] = count;
        for (uint32_t i = 0; i < count; i++)
        {
            Cell* c = &cells[which][i]; c->rounds = rounds; c->times = malloc(rounds * sizeof(*c->times)); const double favour = hold * normal(&s);
            for (uint32_t q = 0; q < rounds; q++) for (uint32_t arm = 0; arm < 4; arm++) { const double a = noise * normal(&s) + (linker_below(&s, 100) < 8 ? outlier * (linker_below(&s, 1000) / 1e3) : 0) + (arm % 2 ? favour : 0); for (uint32_t p = 0; p < places; p++) c->times[q][arm * places + p] = 7e7 * exp(a); }
        }
    }
}
int main(int argc, char** argv)
{
    (void)argc; char kind[16], path[512]; FILE* f = fopen(argv[1], "r"); if (getenv("MAKE")) make((uint32_t)atoi(getenv("MAKE")), (uint32_t)atoi(getenv("ROUNDS")), atof(getenv("NOISE")), atof(getenv("OUT")), atof(getenv("HOLD")), 5000 + strtoull(getenv("MAKESEED"), NULL, 10)); else while (fscanf(f, "%15s %511s", kind, path) == 2) load(path, !strcmp(kind, "equal")); fclose(f);
    const uint32_t draws = atoi(argv[2]); uint32_t looks[20], look_count = 0; for (char* p = strtok(argv[3], ","); p; p = strtok(NULL, ",")) looks[look_count++] = atoi(p);
    const double secs[3] = { atof(argv[4]), atof(argv[5]), atof(argv[6]) }; const uint32_t least = atoi(argv[7]); const bool verbose = argc > 8;
    static const double deltas[4] = { 0, .01, .02, .03 };
    float (*share)[4096][3 + BUSTER_LINKER_HOLDS] = mmap(NULL, BUSTER_LINKER_ROWS * sizeof(*share), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0); int pipes[4][2]; const uint32_t workers = 4; double (*out)[14] = mmap(NULL, BUSTER_LINKER_ROWS * sizeof(*out), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0); const uint32_t boots = getenv("BOOT") ? (uint32_t)atoi(getenv("BOOT")) : 1; float (*each)[128][9] = mmap(NULL, BUSTER_LINKER_ROWS * sizeof(*each), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0); uint32_t* next = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0); (void)pipes;
    for (uint32_t w = 0; w < workers; w++) if (fork() == 0)
    {
        LinkerRow* row = calloc(1, sizeof(*row)); uint32_t which;
        while ((which = __atomic_fetch_add(next, 1, __ATOMIC_RELAXED)) < BUSTER_LINKER_ROWS)
        {
            if (!cell_count[which] || (getenv("ROW") && strcmp(getenv("ROW"), linker_row_name(which)))) continue;
            seed = 1000 + which; const char* name = linker_row_name(which); bool quiet = false; for (size_t i = 0; i < 6; i++) quiet |= !strcmp(quiet_rows[i], name);
            static const char* const longs[] = { "sqlite_g-default", "synth_o-default", "synth_g-default", "buster_self-default", "synthcpp_o-default", "synthcpp_g-default", "text-buster_self", "text-synthcpp_g", "fde-buster_self", "letter-synth_o", "letter-buster_self", "letter-synthcpp_g", "shared-synth_o", "grown-synth_o" }; bool lng = false; for (int q = 0; q < 14; q++) lng |= !strcmp(longs[q], name); row->noisy = linker_is_noisy(which); const double old = getenv("OLD") ? (lng ? 60 : 20) : (lng ? 15 : 5); double all = 0; for (uint32_t i = 0; i < cell_count[which]; i++) all += cells[which][i].rounds;
            const double rate = all / cell_count[which] / old; const uint32_t block = linker_block(which);
            uint32_t rounds = (uint32_t)(rate * secs[quiet ? 0 : lng ? 2 : 1] / block + .5) * block; const uint32_t fewest = (least + block - 1) / block * block; rounds = rounds < fewest ? fewest : rounds;
            const double cell_s = rounds / rate + overhead(which); double pass[4] = { 0 }, time[4] = { 0 }, over[4] = { 0 };
            row->places = linker_is_relink(which) ? 1 : BUSTER_LINKER_PLACES; row->block = block; row->ways = linker_ways(which); const uint32_t runs = BUSTER_LINKER_ARMS * row->places;
            // With BOOT, each of so many times the row's cells themselves are drawn again first, so that their small number shows too. The
            // same cells for both tools, since this draw has a seed of its own. The builds are equal, so either
            // could have been main: each drawn hold swaps them or doesn't. So their difference is none without moving anything.
            for (uint32_t boot = 0; boot < boots; boot++)
            {
            uint32_t pick[MOST_CELLS]; uint64_t own = 77000 + 1000 * which + boot; for (uint32_t i = 0; i < cell_count[which]; i++) pick[i] = boots > 1 ? linker_below(&own, cell_count[which]) : i;
            double before[9]; for (uint32_t k = 0; k < 4; k++) { before[k] = pass[k]; before[4 + k] = over[k]; } before[8] = time[0];
            for (uint32_t d = 0; d < draws; d++)
            {
                row->rounds = 0; bool done[4] = { false }; uint32_t have = 0; memset(row->ends, 0, sizeof(row->ends));
                for (uint32_t l = 0; l < look_count && !(done[0] && done[1] && done[2] && done[3]); l++)
                {
                    for (; have < looks[l]; have++)
                    {
                        for (int part = 0; part < (getenv("MERGE") ? atoi(getenv("MERGE")) : 1); part++) {
                        const Cell* c = &cells[which][pick[below(cell_count[which])]]; const uint32_t arms = below(2); const uint32_t take = rounds < c->rounds ? rounds : c->rounds, from = below((c->rounds - take) / block + 1) * block;
                        for (uint32_t r = 0; r < take; r++) for (uint32_t run = 0; run < runs; run++) row->times[run][row->rounds + r] = c->times[from + r][(run / row->places ^ arms) * row->places + run % row->places];
                        row->rounds += take;
                        } for (uint32_t i = have; i < BUSTER_LINKER_TRIES; i++) row->ends[i] = row->rounds;
                    }
                    const LinkerInterval head = linker_ask(row, LINKER_HEAD); const bool level = linker_level(linker_ask(row, LINKER_MAIN_AGAIN)) && linker_level(linker_ask(row, LINKER_HEAD_AGAIN));
                    if (l == 0 && row->noisy && d < 4096) { LinkerTogether one = { 0 }; linker_join(&one, row); float* to = share[which][d]; to[0] = one.middles; to[1] = one.below; to[2] = one.above; for (uint32_t h = 0; h < BUSTER_LINKER_HOLDS; h++) to[3 + h] = one.holds[h]; }
                    for (uint32_t k = 0; k < 4; k++) if (!done[k])
                    {
                        LinkerInterval moved = head; { const char* w = getenv("WIDE"); const double x = w ? atof(w) : 1; // on top of BUSTER_LINKER_WIDER
 moved.upper = head.middle * pow(head.upper / head.middle, x); moved.lower = head.middle * pow(head.lower / head.middle, x); } moved.middle *= 1 + deltas[k]; moved.lower *= 1 + deltas[k]; moved.upper *= 1 + deltas[k];
                        const LinkerVerdict v = linker_judge(false, level, moved, linker_limit(row)); done[k] = v != LINKER_OPEN || l + 1 == look_count;
                        pass[k] += v == LINKER_WITHIN; over[k] += v == LINKER_OVER; time[k] += done[k] ? have * cell_s : 0;
                    }
                }
            }
            for (uint32_t k = 0; k < 4; k++) { each[which][boot][k] = (float)((pass[k] - before[k]) / draws); each[which][boot][4 + k] = (float)((over[k] - before[4 + k]) / draws); } each[which][boot][8] = (float)((time[0] - before[8]) / draws);
            }
            double* o = out[which]; const double n = (double)draws * boots; o[0] = 1; o[1] = cell_s; for (uint32_t k = 0; k < 4; k++) { o[2 + k] = pass[k] / n; o[6 + k] = time[k] / n; o[10 + k] = over[k] / n; }
        }
        _exit(0);
    }
    while (wait(NULL) > 0) { }
    double t0 = 0, t1 = 0, all = 1, worst0 = 1, w1 = 0, w15 = 0, w2 = 0, m1 = 0, f15 = 0; uint32_t n = 0;
    for (uint32_t i = 0; i < BUSTER_LINKER_ROWS; i++) if (out[i][0] != 0)
    {
        double* o = out[i]; n++; t0 += o[6]; t1 += o[7]; all *= o[2]; worst0 = fmin(worst0, o[2]); w1 = fmax(w1, o[3]); m1 += o[3]; w15 = fmax(w15, o[4]); w2 = fmax(w2, o[5]); f15 += o[12];
        if (verbose) printf("  %-22s %3u cells drawn from, %5.1f s | equal passes %.3f in %4.0f s | 1%% passes %.3f, 1.5%% %.4f, 2%% %.4f, found %.2f %.2f\n", linker_row_name(i), cell_count[i], o[1], o[2], o[6], o[3], o[4], o[5], o[12], o[13]);
    }
    // A line for each row and drawing of its cells: its cells, then the shares that pass and that are over at 0, 1, 1.5 and 2% slower, and the seconds.
    for (uint32_t i = 0; getenv("BOOT") && i < BUSTER_LINKER_ROWS; i++) for (uint32_t b = 0; out[i][0] != 0 && b < boots; b++) { printf("boot %s %u %u", linker_row_name(i), b, cell_count[i]); for (uint32_t k = 0; k < 9; k++) printf(" %g", (double)each[i][b][k]); printf("\n"); }
    printf("looks %u..%u cells %g/%g/%g s: %u rows, equal %.0f min, passes worst %.3f all %.2f | 1%%: worst %.3f mean %.3f | 1.5%%: %.4f | 2%%: %.4f | 1.5%% found %.2f\n", looks[0], looks[look_count - 1], secs[0], secs[1], secs[2], n, t0 / 60, worst0, all, w1, m1 / n, w15, w2, f15 / n);
    { double at[7] = { 0, .003, .005, .0075, .01, .0125, .015 }; uint32_t in[7] = { 0 }, ov[7] = { 0 }; double reach = 0;
    for (uint32_t d = 0; d < draws && d < 4096; d++) { LinkerTogether all = { 0 }; for (uint32_t w = 0; w < BUSTER_LINKER_ROWS; w++) if (out[w][0] != 0 && linker_is_noisy(w)) { float* of = share[w][d]; all.rows++; all.middles += of[0]; all.below += of[1]; all.above += of[2]; for (uint32_t h = 0; h < BUSTER_LINKER_HOLDS; h++) all.holds[h] += of[3 + h]; }
        LinkerInterval m = linker_mean(&all); reach += .5 * log(m.upper / m.lower) / draws; for (int k = 0; k < 7; k++) { LinkerInterval x = m; x.lower *= 1 + at[k]; x.upper *= 1 + at[k]; x.middle *= 1 + at[k]; LinkerVerdict v = linker_judge(false, true, x, BUSTER_LINKER_LIMIT); in[k] += v == LINKER_WITHIN; ov[k] += v == LINKER_OVER; } }
    printf("together, half width %.4f:", reach); for (int k = 0; k < 7; k++) printf(" | %.2f%% slower: within %.3f over %.3f", 100 * at[k], in[k] / (double)draws, ov[k] / (double)draws); puts(""); }
    return 0;
}
