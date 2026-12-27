// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Local trial only. Link with --wrap=clock_gettime,--wrap=sleep. Interpose a virtual
// monotonic clock, trial lock and sample producer. Leave the actual controller, holder,
// pad/corpus order, stop, retest, budget, receipt, failure and report paths in place.
#define main bench_main
#include "bench.c"
#undef main
#include <inttypes.h>

#define BUSTER_S UINT64_C(1000000000)

static void require(bool condition)
{
    if (!condition)
    {
        fputs("fixture error\n", stderr);
        exit(80);
    }
}

static bool mode(const char* name)
{
    return !strcmp(getenv("SCENARIO"), name);
}

static uint64_t value(void)
{
    uint64_t v = 0;
    FILE* f = fopen("tick", "r");
    require(f && fscanf(f, "%" SCNu64, &v) == 1 && !fclose(f));
    return v;
}

static void advance(uint64_t delta)
{
    const uint64_t t = value() + delta;
    FILE* f = fopen("tick", "w");
    require(f && fprintf(f, "%" PRIu64 "\n", t) > 0 && !fclose(f));
}

extern int __real_clock_gettime(clockid_t, struct timespec*);

int __wrap_clock_gettime(clockid_t clock, struct timespec* result)
{
    int status = 0;
    if (clock == CLOCK_MONOTONIC_RAW)
    {
        const uint64_t t = value();
        *result = (struct timespec){ .tv_sec = (time_t)(t / BUSTER_S), .tv_nsec = (long)(t % BUSTER_S) };
    }
    else
    {
        status = __real_clock_gettime(clock, result);
    }
    return status;
}

unsigned __wrap_sleep(unsigned seconds)
{
    printf("sleep %u\n", seconds);
    advance(seconds * BUSTER_S);
    return 0;
}

static void note(void)
{
    const char* key = getenv("NOTE_KEY");
    if (key)
    {
        const WfsSettings s = wfs_settings(".");
        char* args[] = { "superseded", ".", s.identity, (char*)key };
        require(wfs_main("", 4, args) == 0);
    }
}

static int trial(int argc, char** argv)
{
    const int first = value() == BUSTER_S;
    if (argc == 6)
    {
        require(strlen(argv[3]) == 25u);
        setenv("NOTE_KEY", wfb_text("%.16s.00000000", argv[3]), 1);
    }
    const int fd = open("machine.lock", O_RDWR | O_CREAT | O_CLOEXEC, 0600);
    require(fd >= 0);
    if (first)
    {
        // A simulated nightly holds an independent open file description while the first
        // request arrives. Only virtual time passes. No assumption about a queue's order.
        const int nightly = open("machine.lock", O_RDWR | O_CLOEXEC);
        require(nightly >= 0 && flock(nightly, LOCK_EX) == 0);
        require(flock(fd, LOCK_EX | LOCK_NB) < 0 && errno == EWOULDBLOCK);
        advance(7 * BUSTER_S);
        if (mode("changed"))
        {
            note();
        }
        advance(13 * BUSTER_S);
        require(!close(nightly));
    }
    require(!flock(fd, LOCK_EX));
    printf("trial-grant %" PRIu64 "\n", value());
    advance(BUSTER_S / 2);
    // Run the real holder in this process. It execs this trial's sample producer.
    const int status = wfs_main(argv[1], argc - 3, argv + 3);
    advance(BUSTER_S / 100);
    require(!close(fd));
    return status;
}

static void scaled(const char* out, int copies, int rounds, unsigned change, uint64_t scale, const char* receipt)
{
    require(wfs_test_samples("rows", copies, rounds, change, (WfsFault){ 0 }, receipt));
    FILE* input = fopen("rows", "r");
    FILE* output = fopen(out, "w");
    require(input && output);
    char line[512];
    while (fgets(line, sizeof(line), input))
    {
        char* at = strstr(line, " wall_ns=");
        if (at)
        {
            char* end;
            const uint64_t ns = strtoull(at + 9, &end, 10);
            require(fprintf(output, "%.*s%" PRIu64 "%s", (int)(at + 9 - line), line, ns * scale, end) > 0);
        }
        else
        {
            require(fputs(line, output) >= 0);
        }
    }
    require(!ferror(input) && !fclose(input) && !fclose(output));
}

static int producer(const char* receipt)
{
    const char* name = getenv("BENCH_WAVEFRONT_ONLY");
    const char* out = wfb_text("%s/%s.raw", getenv("BENCH_WAVEFRONT_RAW"), name);
    const int copies = atoi(getenv("BENCH_WAVEFRONT_COPIES"));
    const bool again = copies == BUSTER_WFS_COPIES_AGAIN;
    const bool first = strstr(receipt, "cell=p0-shell ") != NULL;
    const bool cold = strstr(receipt, "cell=p0-sqlite3 ") != NULL;
    const bool last = strstr(receipt, "p3696-sqlite3") != NULL;
    const bool costly = !strcmp(name, "shell");
    const bool cut = mode("cut") && strstr(receipt, "cell=p528-shell ");
    require(!again || last);
    int status = 0;
    if (cut)
    {
        require(wfs_test_file(out, "sample round=1"));
        advance(BUSTER_S / 4);
        status = 143;
    }
    else
    {
        uint64_t took = costly ? 25 * BUSTER_S : 5 * BUSTER_S;
        if (first || again)
        {
            took = (first ? 121 : 122) * BUSTER_S;
        }
        else if (cold)
        {
            // The following p528-shell estimate would reach exactly 100 s.
            took = 100 * BUSTER_S - UINT64_C(27) * 16 * 1258 * 100000;
        }
        if (first && mode("inside"))
        {
            advance(2 * BUSTER_S);
            note();
            took -= 2 * BUSTER_S;
        }
        advance(took);
        const unsigned slow = last && (!again || mode("over")) ? 20u : 0u;
        scaled(out, copies, last ? 25 : 13, slow, costly ? 100000 : 10000, receipt);
    }
    return status;
}

static void seed(void)
{
    require(wfs_test_file("tick", "1000000000\n"));
    require(wfs_test_file("machine", "synthetic clock fixture\n") && wfs_test_file("wf_bench", "trial\n"));
    for (unsigned i = 0; i < BUSTER_WFS_PADS; i++)
    {
        require(!wfs_shell("mkdir -p wavefront-inputs base/p%s head/p%s", wfs_pads[i], wfs_pads[i]));
        for (unsigned j = 0; j < 2; j++)
        {
            require(wfs_test_file(wfb_text("%s/p%s/buster-cc", wfs_sides[j], wfs_pads[i]), "trial\n"));
        }
    }
    require(wfs_test_file("wavefront-inputs/fixture", "trial\n"));
    require(!wfs_shell("{ echo 'shell,sqlite3 - %040d %040d' && %s; } >manifest", 1, 2, wfs_hashes("shell,sqlite3")));
}

int main(int argc, char** argv)
{
    require(argc >= 2 && getenv("SCENARIO") && getenv("BUSTER_SWEEP_LOCK") && !getenv("BUSTER_SWEEP_PAUSE"));
    int status = 0;
    if (argc == 2 && !strcmp(argv[1], "seed"))
    {
        seed();
    }
    else if (argc == 4 && !strcmp(argv[1], "--sweep") && !strcmp(argv[2], "time"))
    {
        status = producer(argv[3]);
    }
    else if ((argc == 5 || argc == 6) && !strcmp(argv[2], "--sweep"))
    {
        status = trial(argc, argv);
    }
    else
    {
        status = bench_main(argc, argv);
    }
    return status;
}
