// Many trials of the line with random naps, delays at the lock, failing and killed requests: stress SECONDS SEED
#define main wf_bench_main
#include "bench.c"
#undef main
int main(int argc, char** argv)
{
    if (argc > 1 && strcmp(argv[1], "--line") == 0) return wfl_main(argc - 2, argv + 2);
    const double seconds = atof(argv[1]); uint64_t seed = strtoull(argv[2], NULL, 10); const uint64_t start = wfb_now_ns(); unsigned rounds = 0, kills = 0, bad = 0; double worst = 0;
    const char* base = wfb_corpora_ask("mktemp -d /dev/shm/stress.XXXXXX"); char program[4096] = ""; if (readlink("/proc/self/exe", program, 4095) <= 0) return 2;
    while (!bad && 1e-9 * (double)(wfb_now_ns() - start) < seconds)
    {
        const char* dir = wfb_text("%s/%u", base, rounds); WflTrial trial; if (!wfl_test_trial(dir, &trial)) return 2; const uint64_t begin = wfb_now_ns();
        const unsigned n = 2 + linker_below(&seed, 5); pid_t kids[8]; unsigned turns[8];
        for (unsigned i = 0; i < n; i++)
        {
            const char* c = wfb_text("%s/%c", dir, 'a' + (int)i); const char* self = wfb_text("%s/wf_bench", c); const char* lock = wfb_text("%s/lock%u", dir, i); mkdir(c, 0700); turns[i] = 1 + linker_below(&seed, 5);
            const unsigned failing = linker_below(&seed, 4) == 0 ? 3 : 0;
            wfl_test_script(lock, wfb_text("#!/bin/sh\nsleep 0.0%u\ntest $(($$ %% 7)) -lt %u && exit 4\nexec '%s' \"$@\"\n", linker_below(&seed, 100), failing, trial.lock));
            wfl_test_script(self, wfb_text("#!/bin/sh\nif [ \"$1\" = --line ]; then exec '%s' \"$@\"; fi\nmkdir '%s/busy' 2> /dev/null || { echo overlap >> '%s/bad'; }\nprintf '%c' >> '%s/log'\nsleep 0.00%u\nrmdir '%s/busy'\n", program, dir, dir, 'a' + (int)i, dir, linker_below(&seed, 10), dir));
            const uint64_t mine = seed + i * 7919; fflush(NULL);
            if ((kids[i] = fork()) == 0)
            {
                uint64_t s = mine; (void)prctl(PR_SET_PDEATHSIG, SIGKILL); int log = open(wfb_text("%s/run.log", c), O_WRONLY | O_CREAT, 0600); dup2(log, 1); WflLine line = wfl_join(wfb_text("%s/line", dir), self, c);
                for (unsigned t = 0; t < turns[i]; ) { const int st = wfl_turn(&line, lock, "--test", 10.0 * (turns[i] - t)); if (st == 0) t++; wfl_nap(linker_below(&s, 6) == 0 ? 600 : linker_below(&s, 30)); }
                wfl_leave(&line); _exit(0);
            }
        }
        wfl_test_free(&trial); unsigned left = n; const char* find = wfb_text("pgrep -f -- '--line serve %s/line' | shuf -n 1", dir);
        while (left && !bad)
        {
            int st; pid_t d; while ((d = waitpid(-1, &st, WNOHANG)) > 0) for (unsigned i = 0; i < n; i++) if (kids[i] == d) { left--; if (st) { printf("round %u: %u ended with %d\n", rounds, i, st); bad = 1; } }
            wfl_nap(20); if (linker_below(&seed, 6) == 0) { const long v = atol(wfb_corpora_ask(find)); if (v > 1) { kill((pid_t)v, SIGKILL); kills++; } }
            if (1e-9 * (double)(wfb_now_ns() - begin) > 40) { printf("round %u: %u of %u hang in %s\n", rounds, left, n, dir); bad = 1; }
        }
        if (access(wfb_text("%s/bad", dir), F_OK) == 0) { printf("round %u: holds overlap\n", rounds); bad = 1; }
        const char* log = wfl_test_log(&trial); for (unsigned i = 0; i < n; i++) { unsigned k = 0; for (const char* p = log; *p; p++) k += *p == 'a' + (int)i; if (k < turns[i]) { printf("round %u: %u had %u of %u holds\n", rounds, i, k, turns[i]); bad = 1; } }
        const double took = 1e-9 * (double)(wfb_now_ns() - begin); worst = took > worst ? took : worst; rounds++; if (!bad) (void)system(wfb_text("rm -rf '%s'", dir));
    }
    printf("seed %s: %u rounds, %u servers killed, longest %.1f s, %s\n", argv[2], rounds, kills, worst, bad ? "BAD" : "good"); if (!bad) (void)system(wfb_text("rm -rf '%s'", base)); return (int)bad;
}
