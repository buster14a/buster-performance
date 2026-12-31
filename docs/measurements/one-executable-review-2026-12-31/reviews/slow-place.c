// A slow place in rounds of four, plain, -g1, -g1, plain, and in both orders, with the interval functions of wf_bench. Made-up times: no measurement.
// clang -O1 -w -I BUSTER/src/buster/tools/dev slow-place.c -o slow-place -lm
#define main wfb_main
#include "bench.c" // buster's src/buster/tools/dev/bench.c, by -I
#undef main
static WfbRatioCI student(const double* d, uint32_t n)
{
    double m = 0, s = 0; for (uint32_t i = 0; i < n; i++) m += d[i] / n; for (uint32_t i = 0; i < n; i++) s += (d[i] - m) * (d[i] - m);
    const double h = wfb_student_t975(n - 1.0) * sqrt(s / (n - 1) / n); return (WfbRatioCI){ .ratio = exp(m), .low = exp(m - h), .high = exp(m + h), .ok = true };
}
static int cmpd(const void* a, const void* b) { double x = *(double*)a, y = *(double*)b; return (x > y) - (x < y); }
static double med(double* v, int n) { qsort(v, n, 8, cmpd); return v[n / 2]; }
// slow[4]: each slot's own factor. drift: per slot of time over the whole experiment
static void run(const char* what, double ratio, double offset, double u, double v, const double* slow, int both)
{
    enum { N = 8, R = 15 }; static double t[2][N][4][R]; // order, quartet, A1 B1 B2 A2, round
    const int at[2][4] = { { 0, 1, 2, 3 }, { 3, 2, 0, 1 } }; // the file's slot in A1 B1 B2 A2 and in B2 A2 A1 B1
    const int slot2[4] = { 2, 3, 0, 1 }; (void)at;
    for (int o = 0; o < 2; o++) for (int i = 0; i < N; i++) for (int f = 0; f < 4; f++) for (int r = 0; r < R; r++)
    { const double c = offset + (i - 3.5) * u + (r - 7) * v; const int b = f == 1 || f == 2; const int slot = o == 0 ? f : slot2[f];
      t[o][i][f][r] = floor(10000000.0 * (b ? ratio * exp(c / 2) : exp(-c / 2)) * slow[slot] + 0.5); }
    double files[N], rounds[R];
    for (int i = 0; i < N; i++) { files[i] = 0; for (int o = 0; o <= both; o++) { double m[4]; for (int f = 0; f < 4; f++) { double w[R]; memcpy(w, t[o][i][f], sizeof(w)); m[f] = log(med(w, R)); } files[i] += (m[1] + m[2] - m[0] - m[3]) / 2 / (1 + both); } }
    for (int r = 0; r < R; r++) { rounds[r] = 0; for (int o = 0; o <= both; o++) for (int i = 0; i < N; i++) rounds[r] += (log(t[o][i][1][r]) + log(t[o][i][2][r]) - log(t[o][i][0][r]) - log(t[o][i][3][r])) / 2 / N / (1 + both); }
    const WfbRatioCI a = student(files, N), b = wfb_trimmed_log_ci(rounds, R);
    printf("%-26s %-10s files %.6f [%.6f, %.6f]  rounds %.6f [%.6f, %.6f]\n", what, both ? "both" : "ABBA", a.ratio, a.low, a.high, b.ratio, b.low, b.high);
}
int main(void)
{
    const double first[4] = { 1.007, 1, 1, 1 }, middle[4] = { 1, 1.007, 1, 1 }, any[4] = { 1.004, 0.997, 1.006, 1.001 };
    for (int both = 0; both < 2; both++) { run("control, first slot slow", 1.0, 0.002, 0.0011, 0.0007, first, both); run("debug, first slot slow", 1.102, 0, 0.0004, 0.00025, first, both); run("debug, second slot slow", 1.102, 0, 0.0004, 0.00025, middle, both); run("debug, each slot its own", 1.102, 0, 0.0004, 0.00025, any, both); }
    return 0;
}
