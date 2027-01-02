// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Exact placement counts for one observed case. Included by study.c only.
enum
{
    N = BUSTER_REPEATS,
    VOTES = BUSTER_CANDIDATE,
    WIDTH = 7,
    STEPS = 4,
    MEDIAN = 0,
    MEAN,
    SCAN,
    METHODS,
    CLUSTER = 0,
    SCATTER,
    EVEN,
    PATTERNS,
};

typedef struct Panel Panel;
struct Panel
{
    int x[N];
    int median[BUSTER_ARMS]; // Twice the median.
    int sum[BUSTER_ARMS];
};

typedef struct Counts Counts;
struct Counts
{
    int masks;
    int miss[METHODS][VOTES];
};

static int choose[N + 1][N + 1];

static void combinations(void)
{
    choose[0][0] = 1;
    for (int n = 1; n <= N; n += 1)
    {
        choose[n][0] = 1;
        for (int k = 1; k <= n; k += 1)
        {
            choose[n][k] = choose[n - 1][k - 1] + choose[n - 1][k];
        }
    }
    check(choose[28][7] == 1184040 && choose[28][14] == 40116600, "binomial coefficients");
}

// Explicit masks cover the null, every cluster and all even phases.
static void score(const Panel* p, unsigned mask, int k, Counts* result)
{
    int shifted[N];
    int sum = 0;
    int window = 0;
    int peak = 0;
    for (int i = 0; i < N; i += 1)
    {
        shifted[i] = p->x[i] + ((mask >> i) & 1);
        sum += shifted[i];
        window += shifted[i];
        if (i >= WIDTH)
        {
            window -= shifted[i - WIDTH];
        }
        if (i >= WIDTH - 1 && window > peak)
        {
            peak = window;
        }
    }
    check(sum == p->sum[VOTES] + k && !(mask >> N), "mask size");
    int med = median2(shifted);
    result->masks += 1;
    for (int a = 0; a < VOTES; a += 1)
    {
        bool survives = sum - p->sum[a] <= 14;
        result->miss[MEDIAN][a] += med <= p->median[a];
        result->miss[MEAN][a] += survives;
        result->miss[SCAN][a] += survives && 4 * peak - p->sum[a] <= 28;
    }
}

static void small_sets(const Panel* p, int k, Counts* clusters, Counts* even)
{
    unsigned run = ((unsigned)1 << k) - 1;
    for (int start = 0; start <= N - k; start += 1)
    {
        score(p, run << start, k, clusters);
    }
    int period = k == 28 ? 1 : (k == 14 ? 2 : 4);
    for (int phase = 0; phase < period; phase += 1)
    {
        unsigned mask = 0;
        for (int i = 0; i < N; i += 1)
        {
            if ((i % period == phase) != (k == 21))
            {
                mask |= (unsigned)1 << i;
            }
        }
        score(p, mask, k, even);
    }
}

// Candidate observations occupy at most three adjacent bins in this archive.
// Choosing a, b and c members to shift from those bins fixes both middle ranks.
static void count_medians(const Panel* p, Counts all[STEPS])
{
    int base = p->x[0];
    int freq[3] = { 0 };
    for (int i = 1; i < N; i += 1)
    {
        if (p->x[i] < base)
        {
            base = p->x[i];
        }
    }
    for (int i = 0; i < N; i += 1)
    {
        check(p->x[i] - base < 3, "candidate support");
        freq[p->x[i] - base] += 1;
    }
    for (int a = 0; a <= freq[0]; a += 1)
    {
        for (int b = 0; b <= freq[1]; b += 1)
        {
            for (int c = 0; c <= freq[2]; c += 1)
            {
                int k = a + b + c;
                if (!k || k % WIDTH)
                {
                    continue;
                }
                int ways = choose[freq[0]][a] * choose[freq[1]][b] * choose[freq[2]][c];
                int bins[] = { freq[0] - a, freq[1] + a - b, freq[2] + b - c, c };
                int med = 2 * base;
                int cumulative = 0;
                for (int j = 0; j < 3; j += 1)
                {
                    cumulative += bins[j];
                    med += (cumulative < 14) + (cumulative < 15);
                }
                Counts* t = &all[k / WIDTH - 1];
                t->masks += ways;
                for (int j = 0; j < VOTES; j += 1)
                {
                    if (med <= p->median[j])
                    {
                        t->miss[MEDIAN][j] += ways;
                    }
                }
            }
        }
    }
}

// Count all subsets surviving the scan for one control. Each prefix needs
// only its last six bits and number of shifts. A completed window is final.
// No prefix count can exceed 2^28. Filter the global mean at the end.
static void count_windows(const Panel* p, int a, Counts all[STEPS])
{
    enum { STATES = (unsigned)1 << (WIDTH - 1) };
    int dp[2][STATES][N + 1] = { 0 };
    dp[0][0][0] = 1;
    int window = 0;
    for (int i = 0; i < N; i += 1)
    {
        window += p->x[i];
        if (i >= WIDTH)
        {
            window -= p->x[i - WIDTH];
        }
        int next = (i + 1) % 2;
        memset(dp[next], 0, sizeof(dp[next]));
        for (int suffix = 0; suffix < STATES; suffix += 1)
        {
            for (int bit = 0; bit <= 1; bit += 1)
            {
                unsigned extended = 2 * suffix + bit;
                int shifted = window + __builtin_popcount(extended);
                if (i >= WIDTH - 1 && 4 * shifted - p->sum[a] > 28)
                {
                    continue;
                }
                int* dest = dp[next][extended % STATES];
                for (int k = 0; k <= i; k += 1)
                {
                    dest[k + bit] += dp[i % 2][suffix][k];
                }
            }
        }
    }
    for (int j = 0; j < STEPS; j += 1)
    {
        int k = (j + 1) * WIDTH;
        if (p->sum[VOTES] + k - p->sum[a] <= 14)
        {
            all[j].miss[MEAN][a] = choose[N][k];
            for (int suffix = 0; suffix < STATES; suffix += 1)
            {
                all[j].miss[SCAN][a] += dp[N % 2][suffix][k];
            }
        }
    }
}

static void check_cutoffs(void)
{
    Panel p = { 0 };
    for (int i = 0; i < N; i += 1)
    {
        p.x[i] = 100;
    }
    for (int a = 0; a < BUSTER_ARMS; a += 1)
    {
        p.sum[a] = 2800;
        p.median[a] = 200;
    }
    p.sum[1] -= 1;
    Counts half = { 0 };
    score(&p, 0x5555555, 14, &half);
    check(half.miss[MEAN][0] && !half.miss[MEAN][1] && !half.miss[MEDIAN][0], "14 vs 15, median +0.5");
    Counts seven = { 0 };
    score(&p, 127, 7, &seven);
    score(&p, (unsigned)127 << 21, 7, &seven);
    check(seven.miss[SCAN][0] == 2 && !seven.miss[SCAN][1] && seven.miss[MEAN][1] == 2, "scan tie at both ends");
    Counts split = { 0 };
    score(&p, ((unsigned)7 << 25) | 15, 7, &split);
    check(split.miss[SCAN][1] && split.miss[MEDIAN][1], "no wrap, unchanged median");
}

static void placements(const Panel* p, Counts out[STEPS][PATTERNS])
{
    Counts all[STEPS] = { 0 };
    count_medians(p, all);
    for (int a = 0; a < VOTES; a += 1)
    {
        count_windows(p, a, all);
    }
    for (int j = 0; j < STEPS; j += 1)
    {
        int k = (j + 1) * WIDTH;
        check(all[j].masks == choose[N][k], "subset count");
        Counts* runs = &out[j][CLUSTER];
        Counts* rest = &out[j][SCATTER];
        small_sets(p, k, runs, &out[j][EVEN]);
        rest->masks = k == N ? 1 : all[j].masks - runs->masks;
        for (int m = 0; m < METHODS; m += 1)
        {
            for (int a = 0; a < VOTES; a += 1)
            {
                int left = all[j].miss[m][a] - runs->miss[m][a];
                check(left >= 0 && left <= all[j].masks - runs->masks, "subset partition");
                rest->miss[m][a] = k == N ? all[j].miss[m][a] : left;
            }
        }
    }
}
