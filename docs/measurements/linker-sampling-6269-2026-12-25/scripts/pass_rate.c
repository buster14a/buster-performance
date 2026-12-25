// How often a row of `wf_bench --linker` passes that is slower by so much. From the tools' directory of the frozen commit:
//
//   clang -O3 -march=native -I tools/wavefront pass_rate.c -o pass_rate -lm -lpthread
//   ./pass_rate [--draws N] [--anew N] [--inner N] [--only TEXT] [--most]
//               [--rounds-alone] [--as-before] [--made-up] DIRECTORY...
//
// Each DIRECTORY is a comparison of two equal builds with its raw samples. Comparisons are drawn from them hold by hold and judged by
// the tool's rules:
//
// - A drawn hold is one of the row's real ones. Its blocks of rounds are drawn from that hold alone, and whole (linker_block): ten rounds
//   of a quick link share the copies of the executables, four of a relink give each daemon each set of files once, and a slow link has
//   copies of its own in every round. A last block that took the rounds which were left over is as long as in the hold.
// - What a whole hold does to a build is kept too, and counted once. The builds are equal, so a hold's ratio that isn't 1 is chance, which
//   its rounds explain, or the hold's own effect. Over all holds of a kind of row, as they are more than one row has, the squared ratios
//   say how large the effect is beyond chance. A drawn hold loses its own ratio and gets the effect of any hold of its kind instead: that
//   one's ratio, as much smaller as chance made it larger, and for either build. Quick links, slow links and relinks are kinds of their own:
//   they share their files for ten rounds, for none and for four. So are the default lanes and one lane, and patched relinks and full ones.
// - The builds trade places once for the whole hold, and so may a build's two runs. A head that is slower by X has X added.
// - A cell ends early once its interval is within 0.25%, asked every 20 rounds from the 40th on, of a relink at a block's end.
// - A row is judged after four holds and after eight, in the tool's order: open while a control isn't level or it has fewer than
//   eight blocks, else within or over by the head's interval, which spans those by rounds, by blocks and by holds.
//
// Fixed before the runs: 100000 draws a row, seed 6269, and the exact one-sided 95% bound of Clopper and Pearson. And 200 times the holds
// and their blocks are drawn anew, with 5000 comparisons each, whose bounds' 95th percentile counts. Both have to be below the limits:
// 10% for a head that is 1% slower, 1% for 1.5% and 0.1% for 2%. The kinds' effects are printed with the most that the samples leave
// possible at 95%. --most gives each hold a random effect of that size, to show what it would do.
//
// It judges a hundred of a row's comparisons by the tool's own linker_verdict too, and stops if one is judged otherwise.
// --rounds-alone judges as the tool did before December 25, and --as-before draws as its calibration did: round by round, with the builds
// swapped for each, and nothing of a hold. --made-up takes samples in place of directories whose truth is simulated by itself, with new
// rounds for each comparison: rounds that don't depend on each other, blocks that share a third or all of what they say, holds that
// favour a build, and all that with as few rounds in a hold as slow links and relinks have. It fails if a bound is below the truth.
#define main wf_bench_main
#include "wf_bench.c"
#undef main
#include <pthread.h>
#include <stdatomic.h>

#define RATE_SIZES 4u
#define RATE_THREADS 4u
static const double rate_slower[RATE_SIZES] = { 0.0, 0.01, 0.015, 0.02 };
static const double rate_allowed[RATE_SIZES] = { 1.0, 0.10, 0.01, 0.001 };
static bool rate_rounds_alone;
static bool rate_as_before;
static bool rate_most;

// Holds of one kind of row: how far each one's ratio is from 1, how much of that its rounds explain, and what is the hold's own.
#define RATE_HOLDS 512u
#define RATE_MADE 9u
typedef struct RateKind RateKind;
struct RateKind
{
    const char* name;
    uint32_t holds;
    double ratios[RATE_HOLDS]; // logarithms
    double errors[RATE_HOLDS]; // variances
    double freedoms[RATE_HOLDS]; // degrees of freedom of those
    double effects[RATE_HOLDS];
    double variance; // of the holds' own effects
};

// A row's samples: of each round the head's ratio, main again's and the head again's, as logarithms and less than their hold's middle by
// that, and where the holds end.
typedef struct RateRow RateRow;
struct RateRow
{
    char name[64];
    uint32_t block;
    uint32_t holds;
    uint32_t ends[BUSTER_LINKER_TRIES];
    double (*rounds)[3];
    RateKind* kind;
    // How made-up rounds come about: their scatter, the share of it that a block has in common, and by how much a hold favours a build.
    double noise;
    double shared;
    double favour;
    bool made; // each comparison has new rounds and not some of ROUNDS
};

typedef struct RateCounts RateCounts;
struct RateCounts
{
    uint64_t passed[RATE_SIZES];
    uint64_t found[RATE_SIZES];
    uint64_t holds[RATE_SIZES];    // that the comparisons took
    uint64_t at_two;               // intervals that have the truth after two holds
    uint64_t at_stop[RATE_SIZES];  // and at the look that ended the row
    uint64_t narrow;               // comparisons with a cell that ended early
};

// The values of a series, by round and by block, of the holds so far.
typedef struct RateSeries RateSeries;
struct RateSeries
{
    double rounds[BUSTER_LINKER_SAMPLES];
    double blocks[BUSTER_LINKER_SAMPLES];
    double holds[BUSTER_LINKER_TRIES];
};

typedef struct RateWork RateWork;
struct RateWork
{
    const RateRow* row;
    uint64_t random;
    uint64_t draws;
    RateCounts counts;
    RateSeries series[3]; // the head, main again and the head again
    double scratch[BUSTER_LINKER_SAMPLES];
    bool check; // against the tool's own verdict
    pthread_t thread;
};

static void rate_die(const char* what)
{
    fprintf(stderr, "pass_rate: %s\n", what);
    exit(2);
}

static double rate_uniform(uint64_t* random)
{
    return (double)(linker_random(random) >> 11) * 0x1p-53;
}

// The K-th smallest stands at its place afterwards, with none larger before it and none smaller behind.
static void rate_select(double* values, int32_t count, int32_t k)
{
    int32_t low = 0;
    int32_t high = count - 1;
    while (low < high)
    {
        const double pivot = values[(low + high) / 2];
        int32_t i = low;
        int32_t j = high;
        while (i <= j)
        {
            while (values[i] < pivot)
            {
                i += 1;
            }
            while (values[j] > pivot)
            {
                j -= 1;
            }
            if (i <= j)
            {
                const double other = values[i];
                values[i] = values[j];
                values[j] = other;
                i += 1;
                j -= 1;
            }
        }
        low = j < k ? i : low;
        high = k < i ? j : high;
    }
}

// linker_interval without a full sort: the middle of the logarithms and half their interval.
static double rate_interval(const double* values, uint32_t count, double* scratch, double* reach)
{
    double middle = values[0];
    *reach = INFINITY;
    if (count > 1u)
    {
        const uint32_t cut = count / 5u;
        const uint32_t left = count - 2u * cut;
        memcpy(scratch, values, count * sizeof(double));
        if (cut != 0u)
        {
            rate_select(scratch, (int32_t)count, (int32_t)cut);
            rate_select(scratch + cut, (int32_t)(count - cut), (int32_t)(left - 1u));
        }
        else
        {
            for (uint32_t i = 1u; i < count; i += 1u)
            {
                const double least = scratch[0] < scratch[i] ? scratch[0] : scratch[i];
                scratch[i] = scratch[0] < scratch[i] ? scratch[i] : scratch[0];
                scratch[0] = least;
            }
            for (uint32_t i = 1u; i + 1u < count; i += 1u)
            {
                const double most = scratch[count - 1u] > scratch[i] ? scratch[count - 1u] : scratch[i];
                scratch[i] = scratch[count - 1u] > scratch[i] ? scratch[i] : scratch[count - 1u];
                scratch[count - 1u] = most;
            }
        }
        const double lowest = scratch[cut];
        const double highest = scratch[count - 1u - cut];
        double sum = 0.0;
        for (uint32_t i = cut; i < cut + left; i += 1u)
        {
            sum += scratch[i];
        }
        const double mean = (sum + (double)cut * (lowest + highest)) / (double)count;
        double squares = (double)cut * ((lowest - mean) * (lowest - mean) + (highest - mean) * (highest - mean));
        for (uint32_t i = cut; i < cut + left; i += 1u)
        {
            squares += (scratch[i] - mean) * (scratch[i] - mean);
        }
        const double freedom = (double)(left - 1u);
        *reach = (1.96 + 2.4 / freedom + 3.0 / (freedom * freedom)) * sqrt(squares / (double)(count - 1u)) * sqrt((double)count) / (double)left;
        middle = sum / (double)left;
    }
    return middle;
}

// The blocks of a hold with ROUNDS rounds from FIRST on, whose values go behind the COUNT that are there.
static uint32_t rate_blocks(RateWork* work, RateSeries* series, uint32_t first, uint32_t rounds, uint32_t count)
{
    const uint32_t block = work->row->block;
    for (uint32_t start = 0u; start < rounds; count += 1u)
    {
        const uint32_t size = rounds - start >= 2u * block ? block : rounds - start;
        double reach = 0.0;
        series->blocks[count] = rate_interval(series->rounds + first + start, size, work->scratch, &reach);
        start += size;
    }
    return count;
}

// The middle of all rounds, and where the interval ends that spans the rounds', the blocks' and the holds' own. ENDS are its logarithms.
static double rate_answer(RateWork* work, const RateSeries* series, uint32_t rounds, uint32_t blocks, uint32_t holds, double ends[2])
{
    double reach = 0.0;
    const double middle = rate_interval(series->rounds, rounds, work->scratch, &reach);
    ends[0] = middle - reach;
    ends[1] = middle + reach;
    if (!rate_rounds_alone && work->row->block > 1u)
    {
        const double other = rate_interval(series->blocks, blocks, work->scratch, &reach);
        ends[0] = fmin(ends[0], other - reach);
        ends[1] = fmax(ends[1], other + reach);
    }
    if (!rate_rounds_alone)
    {
        static const double student[BUSTER_LINKER_TRIES - 1u] = { 12.706, 4.303, 3.182, 2.776, 2.571, 2.447, 2.365 };
        double sum = 0.0;
        double squares = 0.0;
        for (uint32_t i = 0u; i < holds; i += 1u)
        {
            sum += series->holds[i];
        }
        for (uint32_t i = 0u; i < holds; i += 1u)
        {
            squares += (series->holds[i] - sum / holds) * (series->holds[i] - sum / holds);
        }
        reach = holds > 1u ? student[holds - 2u] * sqrt(squares / (holds - 1u) / holds) : INFINITY;
        ends[0] = fmin(ends[0], sum / holds - reach);
        ends[1] = fmax(ends[1], sum / holds + reach);
    }
    return middle;
}

static double rate_normal(uint64_t* random)
{
    return sqrt(-2.0 * log(1.0 - rate_uniform(random))) * cos(6.283185307179586 * rate_uniform(random));
}

// A made-up hold of SIZE rounds.
static void rate_make(const RateRow* row, double (*rounds)[3], uint32_t size, uint64_t* random)
{
    double common[4] = { 0.0 };
    const double favour = linker_below(random, 2u) != 0u ? row->favour : -row->favour;
    for (uint32_t round = 0u; round < size; round += 1u)
    {
        double runs[4];
        for (uint32_t arm = 0u; arm < 4u; arm += 1u)
        {
            common[arm] = round % row->block == 0u ? rate_normal(random) : common[arm];
            runs[arm] = row->noise * (sqrt(row->shared) * common[arm] + sqrt(1.0 - row->shared) * rate_normal(random)) + (arm % 2u == 1u ? favour : 0.0);
        }
        rounds[round][0] = 0.5 * (runs[1] + runs[3] - runs[0] - runs[2]);
        rounds[round][1] = runs[2] - runs[0];
        rounds[round][2] = runs[3] - runs[1];
    }
}

// Draws a hold behind the ROUNDS rounds that are there, as long as one of the row's own, and says how many rounds it has.
static uint32_t rate_draw(RateWork* work, uint32_t rounds)
{
    const RateRow* const row = work->row;
    static _Thread_local double made[BUSTER_LINKER_ROUNDS][3];
    const uint32_t hold = linker_below(&work->random, row->holds);
    const uint32_t begin = hold != 0u ? row->ends[hold - 1u] : 0u;
    const uint32_t size = row->ends[hold] - begin;
    const double (*const has)[3] = row->made ? (const double (*)[3])made : (const double (*)[3])(row->rounds + begin);
    const bool before = rate_as_before && !row->made;
    double effect = 0.0;
    if (row->made)
    {
        rate_make(row, made, size, &work->random);
    }
    else if (!before)
    {
        effect = rate_most ? sqrt(row->kind->variance) * rate_normal(&work->random) : row->kind->effects[linker_below(&work->random, row->kind->holds)];
    }
    uint32_t trade = linker_below(&work->random, 8u);
    for (uint32_t drawn = 0u; drawn < size;)
    {
        // A whole block of this hold, and at its end one that took what was left over.
        const uint32_t step = before ? 1u : row->block;
        const uint32_t length = before ? 1u : size - drawn >= 2u * step ? step : size - drawn;
        const uint32_t from = row->made ? drawn : step * linker_below(&work->random, (size - length) / step + 1u);
        trade = before ? linker_below(&work->random, 8u) : trade;
        const bool builds = (trade & 1u) != 0u;
        for (uint32_t i = 0u; i < length; i += 1u)
        {
            const double* const values = has[from + i];
            work->series[0].rounds[rounds + drawn + i] = builds ? -(effect + values[0]) : effect + values[0];
            work->series[1].rounds[rounds + drawn + i] = (trade & 2u) != 0u ? -values[builds ? 2 : 1] : values[builds ? 2 : 1];
            work->series[2].rounds[rounds + drawn + i] = (trade & 4u) != 0u ? -values[builds ? 1 : 2] : values[builds ? 1 : 2];
        }
        drawn += length;
    }
    // Where the cell ends early.
    uint32_t end = size;
    for (uint32_t at = BUSTER_LINKER_FEWEST; at < end; at += 20u)
    {
        // A whole cell that is far from that narrow has no part that is.
        double reach = 0.0;
        if (at == BUSTER_LINKER_FEWEST)
        {
            (void)rate_interval(work->series[0].rounds + rounds, size, work->scratch, &reach);
        }
        if (reach > 2.0 * BUSTER_LINKER_NARROW)
        {
            break;
        }
        RateSeries* const spare = &work->series[0];
        const double middle = rate_interval(spare->rounds + rounds, at, work->scratch, &reach);
        double low = middle - reach;
        double high = middle + reach;
        if (!rate_rounds_alone && row->block > 1u && reach <= 1.2 * BUSTER_LINKER_NARROW)
        {
            double means[BUSTER_LINKER_ROUNDS];
            uint32_t count = 0u;
            for (uint32_t start = 0u; start < at; count += 1u)
            {
                const uint32_t length = at - start >= 2u * row->block ? row->block : at - start;
                double unused = 0.0;
                means[count] = rate_interval(spare->rounds + rounds + start, length, work->scratch, &unused);
                start += length;
            }
            double wide = 0.0;
            const double other = rate_interval(means, count, work->scratch, &wide);
            low = fmin(low, other - wide);
            high = fmax(high, other + wide);
        }
        end = 0.5 * (exp(high) - exp(low)) <= BUSTER_LINKER_NARROW ? at : end;
    }
    return end;
}

static bool rate_level(const double ends[2])
{
    return exp(ends[0]) <= 1.0 + BUSTER_LINKER_CONTROL && exp(ends[1]) >= 1.0 - BUSTER_LINKER_CONTROL;
}

// One comparison, for each size of the head at once.
static void rate_compare(RateWork* work, LinkerRow* own)
{
    bool open[RATE_SIZES] = { true, true, true, true };
    uint32_t rounds = 0u;
    uint32_t blocks = 0u;
    uint32_t left = RATE_SIZES;
    bool narrow = false;
    if (own != NULL)
    {
        *own = (LinkerRow){ .places = 1u, .block = work->row->block };
    }
    for (uint32_t hold = 1u; hold <= BUSTER_LINKER_TRIES && left != 0u; hold += 1u)
    {
        const uint32_t drawn = rate_draw(work, rounds);
        uint32_t count = blocks;
        for (uint32_t k = 0u; k < 3u; k += 1u)
        {
            count = rate_blocks(work, &work->series[k], rounds, drawn, blocks);
            double unused = 0.0;
            work->series[k].holds[hold - 1u] = rate_interval(work->series[k].rounds + rounds, drawn, work->scratch, &unused);
        }
        rounds += drawn;
        blocks = count;
        for (uint32_t later = hold - 1u; own != NULL && later < BUSTER_LINKER_TRIES; later += 1u)
        {
            own->ends[later] = rounds;
        }
        if (hold % BUSTER_LINKER_HOLDS == 0u)
        {
            double ends[3][2];
            for (uint32_t k = 0u; k < 3u; k += 1u)
            {
                (void)rate_answer(work, &work->series[k], rounds, blocks, hold, ends[k]);
            }
            const bool level = rate_level(ends[1]) && rate_level(ends[2]) && (rate_rounds_alone || blocks >= BUSTER_LINKER_BLOCKS);
            const bool covers = ends[0][0] <= 0.0 && ends[0][1] >= 0.0;
            work->counts.at_two += hold == BUSTER_LINKER_HOLDS && covers ? 1u : 0u;
            for (uint32_t s = 0u; s < RATE_SIZES; s += 1u)
            {
                const double slower = log1p(rate_slower[s]);
                const bool within = level && exp(slower + ends[0][1]) <= BUSTER_LINKER_LIMIT;
                const bool over = level && !within && exp(slower + ends[0][0]) > BUSTER_LINKER_LIMIT;
                if (own != NULL && !rate_rounds_alone)
                {
                    // The same comparison as the tool would have it on its disk.
                    own->rounds = rounds;
                    for (uint32_t i = 0u; i < rounds; i += 1u)
                    {
                        const double main_again = work->series[1].rounds[i];
                        const double head_again = work->series[2].rounds[i];
                        const double head = work->series[0].rounds[i] + log1p(rate_slower[s]) + 0.5 * main_again - 0.5 * head_again;
                        own->times[0][i] = 1e6;
                        own->times[1][i] = 1e6 * exp(head);
                        own->times[2][i] = 1e6 * exp(main_again);
                        own->times[3][i] = 1e6 * exp(head + head_again);
                    }
                    if (linker_verdict(own) != (within ? LINKER_WITHIN : over ? LINKER_OVER : LINKER_OPEN))
                    {
                        rate_die("a comparison is judged otherwise by the tool itself");
                    }
                }
                if (open[s] && (within || over || hold == BUSTER_LINKER_TRIES))
                {
                    open[s] = false;
                    left -= 1u;
                    work->counts.passed[s] += within ? 1u : 0u;
                    work->counts.found[s] += over ? 1u : 0u;
                    work->counts.holds[s] += hold;
                    work->counts.at_stop[s] += covers ? 1u : 0u;
                }
            }
        }
        narrow = narrow || drawn < work->row->ends[0];
    }
    work->counts.narrow += narrow ? 1u : 0u;
}

static void* rate_thread(void* argument)
{
    RateWork* const work = argument;
    for (uint64_t i = 0u; i < work->draws; i += 1u)
    {
        rate_compare(work, NULL);
    }
    return NULL;
}

// DRAWS comparisons of a row, on all threads. Each thread has random numbers of its own, by the seed, the row and STREAM.
static RateCounts rate_run(const RateRow* row, uint64_t draws, uint64_t stream)
{
    static RateWork* works[RATE_THREADS];
    RateCounts all = { 0 };
    for (uint32_t i = 0u; i < RATE_THREADS; i += 1u)
    {
        works[i] = works[i] != NULL ? works[i] : malloc(sizeof(RateWork));
        if (works[i] == NULL)
        {
            rate_die("out of memory");
        }
        const uint64_t name = linker_hash((const uint8_t*)row->name, strlen(row->name));
        works[i]->row = row;
        works[i]->random = UINT64_C(6269) * UINT64_C(0x9e3779b97f4a7c15) ^ name ^ (stream * 64u + i + 1u) * UINT64_C(0xd1342543de82ef95);
        works[i]->draws = draws / RATE_THREADS + (i < draws % RATE_THREADS ? 1u : 0u);
        works[i]->counts = (RateCounts){ 0 };
        if (pthread_create(&works[i]->thread, NULL, rate_thread, works[i]) != 0)
        {
            rate_die("can't start a thread");
        }
    }
    for (uint32_t i = 0u; i < RATE_THREADS; i += 1u)
    {
        pthread_join(works[i]->thread, NULL);
        const RateCounts* const counts = &works[i]->counts;
        for (uint32_t s = 0u; s < RATE_SIZES; s += 1u)
        {
            all.passed[s] += counts->passed[s];
            all.found[s] += counts->found[s];
            all.holds[s] += counts->holds[s];
            all.at_stop[s] += counts->at_stop[s];
        }
        all.at_two += counts->at_two;
        all.narrow += counts->narrow;
    }
    return all;
}

// The exact one-sided 95% bound of a share of which K of N were seen: where so few or fewer have a chance of 5%.
static double rate_bound(uint64_t k, uint64_t n)
{
    double low = 0.0;
    double high = 1.0;
    for (uint32_t step = 0u; k < n && step < 60u; step += 1u)
    {
        const double p = 0.5 * (low + high);
        double term = (double)n * log1p(-p);
        double most = term;
        double sum = 1.0;
        for (uint64_t i = 1u; i <= k; i += 1u)
        {
            term += log((double)(n - i + 1u) / (double)i) + log(p) - log1p(-p);
            sum = term > most ? sum * exp(most - term) + 1.0 : sum + exp(term - most);
            most = term > most ? term : most;
        }
        const bool likely = most + log(sum) > log(0.05);
        low = likely ? p : low;
        high = likely ? high : p;
    }
    return k < n ? high : 1.0;
}

// How much more a variance's inverse is on average than the inverse of what it estimates, which is little for a long hold and a
// third for one of 13 rounds. Without it holds that look quieter than they are speak too loudly, and chance looks like an effect.
static double rate_inverse(double freedom)
{
    return freedom > 3.0 ? (freedom - 2.0) / freedom : 0.25;
}

// What the holds of a kind do beyond chance: the squared ratios by what the rounds explain are one each on average without it.
static void rate_effects(RateKind* kind)
{
    double excess = 0.0;
    double weights = 0.0;
    for (uint32_t i = 0u; i < kind->holds; i += 1u)
    {
        const double weight = rate_inverse(kind->freedoms[i]) / kind->errors[i];
        excess += weight * kind->ratios[i] * kind->ratios[i] - 1.0;
        weights += weight;
    }
    kind->variance = kind->holds != 0u ? fmax(excess / weights, 0.0) : 0.0;
    for (uint32_t i = 0u; i < kind->holds; i += 1u)
    {
        kind->effects[i] = kind->variance != 0.0 ? kind->ratios[i] * sqrt(kind->variance / (kind->variance + kind->errors[i])) : 0.0;
    }
}

// The row's holds drawn anew, and in each its blocks, and the kind's holds.
static RateRow rate_anew(const RateRow* row, uint64_t* random, double (*rounds)[3], RateKind* kind)
{
    RateRow anew = *row;
    anew.rounds = rounds;
    anew.kind = kind;
    uint32_t count = 0u;
    for (uint32_t hold = 0u; hold < row->holds; hold += 1u)
    {
        const uint32_t like = linker_below(random, row->holds);
        const uint32_t begin = like != 0u ? row->ends[like - 1u] : 0u;
        const uint32_t blocks = (row->ends[like] - begin) / row->block;
        for (uint32_t i = 0u; i < blocks; i += 1u)
        {
            memcpy(rounds[count], row->rounds[begin + row->block * linker_below(random, blocks)], row->block * sizeof(rounds[0]));
            count += row->block;
        }
        // The blocks drawn anew have a middle of their own by chance alone, which isn't the hold's effect.
        static double values[BUSTER_LINKER_SAMPLES];
        static double scratch[BUSTER_LINKER_SAMPLES];
        const uint32_t size = blocks * row->block;
        for (uint32_t k = 0u; k < 3u && !rate_as_before; k += 1u)
        {
            for (uint32_t i = 0u; i < size; i += 1u)
            {
                values[i] = rounds[count - size + i][k];
            }
            double reach = 0.0;
            const double middle = rate_interval(values, size, scratch, &reach);
            for (uint32_t i = 0u; i < size; i += 1u)
            {
                rounds[count - size + i][k] -= middle;
            }
        }
        anew.ends[hold] = count;
    }
    *kind = *row->kind;
    for (uint32_t i = 0u; i < kind->holds; i += 1u)
    {
        const uint32_t like = linker_below(random, kind->holds);
        kind->ratios[i] = row->kind->ratios[like];
        kind->errors[i] = row->kind->errors[like];
        kind->freedoms[i] = row->kind->freedoms[like];
    }
    rate_effects(kind);
    return anew;
}

static int rate_least(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return x < y ? -1 : x > y ? 1 : 0;
}

// The share of a chi-square distribution below X, by the series of the incomplete gamma function.
static double rate_chi_square(double x, double freedom)
{
    const double a = 0.5 * freedom;
    double term = 1.0 / a;
    double sum = term;
    for (uint32_t i = 1u; i < 1000u; i += 1u)
    {
        term *= 0.5 * x / (a + i);
        sum += term;
    }
    return x > 0.0 ? sum * exp(-0.5 * x + a * log(0.5 * x) - lgamma(a)) : 0.0;
}

// Takes each hold's own middles out of a row's rounds, and puts its ratio and what its rounds explain of that into the row's kind.
static void rate_settle(RateRow* row)
{
    static double values[BUSTER_LINKER_SAMPLES];
    static double means[BUSTER_LINKER_SAMPLES];
    static double scratch[BUSTER_LINKER_SAMPLES];
    for (uint32_t hold = 0u; hold < row->holds; hold += 1u)
    {
        const uint32_t begin = hold != 0u ? row->ends[hold - 1u] : 0u;
        const uint32_t size = row->ends[hold] - begin;
        for (uint32_t k = 0u; k < 3u; k += 1u)
        {
            for (uint32_t i = 0u; i < size; i += 1u)
            {
                values[i] = row->rounds[begin + i][k];
            }
            double reach = 0.0;
            const double middle = rate_interval(values, size, scratch, &reach);
            uint32_t count = 0u;
            for (uint32_t start = 0u; start < size; count += 1u)
            {
                const uint32_t length = size - start >= 2u * row->block ? row->block : size - start;
                double unused = 0.0;
                means[count] = rate_interval(values + start, length, scratch, &unused);
                start += length;
            }
            double other = 0.0;
            (void)rate_interval(means, count, scratch, &other);
            reach = count >= 4u && other > reach ? other : reach;
            for (uint32_t i = 0u; i < size && !rate_as_before; i += 1u)
            {
                row->rounds[begin + i][k] -= middle;
            }
            if (k == 0u && row->kind->holds < RATE_HOLDS)
            {
                // A 95% interval reaches as far as Student's t for so many samples.
                const double freedom = (double)(count >= 4u ? count - 2u * (count / 5u) : size) - 1.0;
                const double error = reach / (1.96 + 2.4 / freedom + 3.0 / (freedom * freedom));
                row->kind->ratios[row->kind->holds] = middle;
                row->kind->errors[row->kind->holds] = error * error;
                row->kind->freedoms[row->kind->holds] = freedom - (count >= 4u ? 0.0 : 2.0 * (double)(size / 5u));
                row->kind->holds += 1u;
            }
        }
    }
}

// Prints what the holds of each kind do beyond chance, and the most that the samples leave possible: with a larger effect squared ratios
// as small as these would come in less than 5% of the cases. With --most that is the effect from then on.
static void rate_print_kinds(RateKind* kinds, uint32_t count)
{
    puts("| Rows | Holds | Rounds explain, of one | A hold's own effect | At most, 95% | Squared ratios over what the rounds explain |\n| --- | ---: | ---: | ---: | ---: | ---: |");
    for (uint32_t k = 0u; k < count; k += 1u)
    {
        RateKind* const kind = &kinds[k];
        rate_effects(kind);
        double low = 0.0;
        double high = 0.05;
        for (uint32_t step = 0u; step < 60u && kind->holds != 0u; step += 1u)
        {
            const double effect = 0.5 * (low + high);
            double sum = 0.0;
            for (uint32_t i = 0u; i < kind->holds; i += 1u)
            {
                sum += kind->ratios[i] * kind->ratios[i] / (kind->errors[i] / rate_inverse(kind->freedoms[i]) + effect * effect);
            }
            const bool likely = rate_chi_square(sum, kind->holds) >= 0.05;
            low = likely ? effect : low;
            high = likely ? high : effect;
        }
        double error = 0.0;
        double ratio = 0.0;
        for (uint32_t i = 0u; i < kind->holds; i += 1u)
        {
            error += kind->errors[i] / kind->holds;
            ratio += rate_inverse(kind->freedoms[i]) * kind->ratios[i] * kind->ratios[i] / kind->errors[i] / kind->holds;
        }
        if (kind->holds != 0u)
        {
            printf("| %s | %u | %.2f%% | %.2f%% | %.2f%% | %.2f |\n", kind->name, kind->holds, 100.0 * sqrt(error), 100.0 * sqrt(kind->variance), 100.0 * low, ratio);
        }
        kind->variance = rate_most ? low * low : kind->variance;
    }
    puts("");
}

// Prints a row. TRUTH, if there is one, is what the rates are in truth: then the row is good if no bound is below it.
static bool rate_print(const RateRow* row, const RateCounts* truth, uint64_t draws, uint32_t outer, uint64_t inner)
{
    RateWork* const work = malloc(sizeof(RateWork));
    LinkerRow* const own = malloc(sizeof(LinkerRow));
    double (*const rounds)[3] = malloc(sizeof(double[3]) * (BUSTER_LINKER_SAMPLES + 1u));
    RateKind* const kind = malloc(sizeof(RateKind));
    double* const bounds = malloc(sizeof(double) * RATE_SIZES * (outer + 1u));
    if (work == NULL || own == NULL || rounds == NULL || kind == NULL || bounds == NULL)
    {
        rate_die("out of memory");
    }
    work->row = row;
    work->random = 99u;
    work->counts = (RateCounts){ 0 };
    for (uint32_t i = 0u; i < 100u; i += 1u)
    {
        rate_compare(work, own);
    }
    const RateCounts all = rate_run(row, draws, 0u);
    uint64_t random = UINT64_C(6269) ^ linker_hash((const uint8_t*)row->name, strlen(row->name));
    for (uint32_t i = 0u; i < outer; i += 1u)
    {
        const RateRow anew = rate_anew(row, &random, rounds, kind);
        const RateCounts counts = rate_run(&anew, inner, i + 1u);
        for (uint32_t s = 0u; s < RATE_SIZES; s += 1u)
        {
            bounds[s * outer + i] = rate_bound(counts.passed[s], inner);
        }
    }
    printf("| %s | %u | %u | %.1f%% |", row->name, row->holds, row->ends[row->holds - 1u], 100.0 * (double)all.passed[0] / (double)draws);
    bool good = true;
    for (uint32_t s = 1u; s < RATE_SIZES; s += 1u)
    {
        double* const sorted = bounds + s * outer;
        qsort(sorted, outer, sizeof(double), rate_least);
        const double one = rate_bound(all.passed[s], draws);
        const double two = outer != 0u ? sorted[(uint32_t)ceil(0.95 * outer) - 1u] : 0.0;
        good = good && (truth != NULL ? fmax(one, two) >= (double)truth->passed[s] / (double)draws : one < rate_allowed[s] && two < rate_allowed[s]);
        printf(" %.3g%% (%.3g, %.3g) |", 100.0 * (double)all.passed[s] / (double)draws, 100.0 * one, 100.0 * two);
    }
    printf(" %.1f%% | %.1f%% | %.1f%% | %.1f%% | %.1f%% | %.1f | %s |\n", 100.0 * (double)all.found[2] / (double)draws, 100.0 * (double)all.found[3] / (double)draws, 100.0 * (double)all.at_two / (double)draws,
           100.0 * (double)all.at_stop[0] / (double)draws, 100.0 * (double)all.at_stop[1] / (double)draws, (double)all.holds[0] / (double)draws, good ? "good" : truth != NULL ? "**a bound below the truth**" : "**over a limit**");
    if (truth != NULL)
    {
        printf("| in truth | | | %.1f%% | %.3g%% | %.3g%% | %.3g%% | %.1f%% | %.1f%% | %.1f%% | %.1f%% | %.1f%% | %.1f | |\n", 100.0 * (double)truth->passed[0] / (double)draws, 100.0 * (double)truth->passed[1] / (double)draws,
               100.0 * (double)truth->passed[2] / (double)draws, 100.0 * (double)truth->passed[3] / (double)draws, 100.0 * (double)truth->found[2] / (double)draws, 100.0 * (double)truth->found[3] / (double)draws,
               100.0 * (double)truth->at_two / (double)draws, 100.0 * (double)truth->at_stop[0] / (double)draws, 100.0 * (double)truth->at_stop[1] / (double)draws, (double)truth->holds[0] / (double)draws);
    }
    fflush(stdout);
    free(work);
    free(own);
    free(rounds);
    free(kind);
    free(bounds);
    return good;
}

// A made-up row: HOLDS holds of SIZE rounds in blocks of BLOCK, and a kind of its own, which has ALL holds, as if of other rows too.
static RateRow rate_made_up(const char* name, uint32_t holds, uint32_t all, uint32_t size, uint32_t block, double noise, double shared, double favour, RateKind* kind)
{
    RateRow row = { .block = block, .holds = holds, .noise = noise, .shared = shared, .favour = favour, .kind = kind };
    snprintf(row.name, sizeof(row.name), "%s", name);
    row.rounds = malloc(size * holds * sizeof(double[3]));
    uint64_t random = 6269u;
    for (uint32_t hold = 0u; hold < holds; hold += 1u)
    {
        rate_make(&row, row.rounds + size * hold, size, &random);
        row.ends[hold] = size * (hold + 1u);
    }
    rate_settle(&row);
    RateRow other = row;
    other.rounds = malloc(size * holds * sizeof(double[3]));
    while (kind->holds + holds <= all)
    {
        for (uint32_t hold = 0u; hold < holds; hold += 1u)
        {
            rate_make(&row, other.rounds + size * hold, size, &random);
        }
        rate_settle(&other);
    }
    free(other.rounds);
    return row;
}

int main(int argc, char** argv)
{
    uint64_t draws = 100000u;
    uint32_t outer = 200u;
    uint64_t inner = 5000u;
    const char* only = "";
    bool made_up = false;
    int first = 1;
    for (; first < argc && argv[first][0] == '-'; first += 1)
    {
        const bool more = first + 1 < argc;
        if (strcmp(argv[first], "--rounds-alone") == 0)
        {
            rate_rounds_alone = true;
        }
        else if (strcmp(argv[first], "--as-before") == 0)
        {
            rate_as_before = true;
        }
        else if (strcmp(argv[first], "--most") == 0)
        {
            rate_most = true;
        }
        else if (strcmp(argv[first], "--made-up") == 0)
        {
            made_up = true;
        }
        else if (more && strcmp(argv[first], "--only") == 0)
        {
            only = argv[++first];
        }
        else if (more && strcmp(argv[first], "--draws") == 0)
        {
            draws = strtoull(argv[++first], NULL, 10);
        }
        else if (more && strcmp(argv[first], "--anew") == 0)
        {
            outer = (uint32_t)strtoull(argv[++first], NULL, 10);
        }
        else if (more && strcmp(argv[first], "--inner") == 0)
        {
            inner = strtoull(argv[++first], NULL, 10);
        }
        else
        {
            rate_die("an option that it doesn't know");
        }
    }
    static RateKind kinds[RATE_MADE] = { { .name = "quick links, default lanes" }, { .name = "quick links, one lane" }, { .name = "slow links, default lanes" }, { .name = "slow links, one lane" }, { .name = "relinks that are patched" }, { .name = "relinks in full" } };
    static RateRow rows[5u * BUSTER_LINKER_ROWS];
    uint32_t count = 0u;
    static const struct
    {
        const char* name;
        uint32_t holds;
        double noise;
        double shared;
        double favour;
        uint32_t size;
        uint32_t block;
    } made[RATE_MADE] = {
        { "rounds alone", 8u, 0.03, 0.0, 0.0, 400u, 10u },
        { "blocks share a third", 8u, 0.03, 1.0 / 3.0, 0.0, 400u, 10u },
        { "blocks share all", 8u, 0.03, 1.0, 0.0, 400u, 10u },
        { "holds favour a build by 0.6%", 8u, 0.003, 0.0, 0.006, 400u, 10u },
        { "the same, and blocks share a third", 8u, 0.03, 1.0 / 3.0, 0.006, 400u, 10u },
        // As a slow link has them, and a relink: few rounds, and an interval that is as wide as theirs.
        { "13 rounds a hold", 2u, 0.008, 0.0, 0.0, 13u, 1u },
        { "30 rounds a hold", 2u, 0.012, 0.0, 0.0, 30u, 1u },
        { "68 rounds a hold, blocks of four", 2u, 0.03, 1.0 / 3.0, 0.0, 68u, 4u },
        { "30 rounds, and holds favour a build by 0.3%", 2u, 0.012, 0.0, 0.003, 30u, 1u },
    };
    for (uint32_t i = 0u; made_up && i < RATE_MADE; i += 1u)
    {
        kinds[i].name = made[i].name;
        rows[count] = rate_made_up(made[i].name, made[i].holds, 40u, made[i].size, made[i].block, made[i].noise, made[i].shared, made[i].favour, &kinds[i]);
        count += strstr(made[i].name, only) != NULL ? 1u : 0u;
    }
    for (int d = first; d < argc && !made_up; d += 1)
    {
        const LinkerSettings settings = linker_settings(argv[d]);
        for (uint32_t which = 0u; which < BUSTER_LINKER_ROWS; which += 1u)
        {
            LinkerRow* const samples = linker_row_wanted(&settings, which) ? linker_row(argv[d], &settings, which) : NULL;
            if (samples != NULL && samples->rounds != 0u && count < sizeof(rows) / sizeof(rows[0]))
            {
                RateRow* const row = &rows[count];
                *row = (RateRow){ .block = linker_block(which), .kind = &kinds[linker_is_relink(which) ? (linker_row_edit(which)->patched ? 4u : 5u) : which % 2u + (linker_block(which) == 1u ? 2u : 0u)] };
                snprintf(row->name, sizeof(row->name), "%s", linker_row_name(which));
                row->rounds = malloc(samples->rounds * sizeof(double[3]));
                for (uint32_t round = 0u; round < samples->rounds; round += 1u)
                {
                    const double runs[4] = { linker_round_log(samples, 0u, round), linker_round_log(samples, 1u, round), linker_round_log(samples, 2u, round), linker_round_log(samples, 3u, round) };
                    row->rounds[round][0] = 0.5 * (runs[1] + runs[3] - runs[0] - runs[2]);
                    row->rounds[round][1] = runs[2] - runs[0];
                    row->rounds[round][2] = runs[3] - runs[1];
                }
                for (uint32_t hold = 0u; hold < BUSTER_LINKER_TRIES; hold += 1u)
                {
                    if (samples->ends[hold] > (row->holds != 0u ? row->ends[row->holds - 1u] : 0u))
                    {
                        row->ends[row->holds] = samples->ends[hold];
                        row->holds += 1u;
                    }
                }
                rate_settle(row);
                count += 1u;
            }
            free(samples);
        }
    }
    rate_print_kinds(kinds, RATE_MADE);
    printf("%llu comparisons a row, and %u times %llu from samples that are drawn anew. In brackets both bounds.\n\n", (unsigned long long)draws, outer, (unsigned long long)inner);
    puts("| Row | Holds | Rounds | Passes, 0% slower | 1% | 1.5% | 2% | Found, 1.5% | 2% | Interval has the truth: at two holds | at the end, 0% | at the end, 1% | Holds, 0% | |");
    puts("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |");
    bool good = true;
    uint32_t judged = 0u;
    for (uint32_t i = 0u; i < count; i += 1u)
    {
        if (strstr(rows[i].name, only) != NULL)
        {
            RateRow anew = rows[i];
            anew.made = made_up;
            const RateCounts truth = made_up ? rate_run(&anew, draws, 1000000u) : (RateCounts){ 0 };
            good = rate_print(&rows[i], made_up ? &truth : NULL, draws, outer, inner) && good;
            judged += 1u;
        }
    }
    printf("\n%u rows, %s\n", judged, made_up ? (good ? "no bound is below the truth" : "**bounds below the truth**") : good && judged != 0u ? "all below the limits" : "**not all below the limits**");
    return good && judged != 0u ? 0 : 1;
}
