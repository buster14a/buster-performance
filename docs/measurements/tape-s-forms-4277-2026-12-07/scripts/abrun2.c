// abrun2 ROUNDS BASE LIST_BASE HEAD LIST_HEAD: #4277's A/B of two compilers. Runs every line of LIST_BASE with BASE
// and every line of LIST_HEAD with HEAD, ROUNDS + 1 times (the first round a warm-up, not reported), the two in turn
// and the first of them alternating by round. Each line is a directory and then the compiler's arguments, separated by
// tabs; the compiler (an absolute path) runs in that directory with its output to /dev/null. Prints each counted
// round's time of each side (elapsed_ns), then each side's median and the per-round ratio head/base's median; exits 1
// if any run fails or exits otherwise than 0. (Adapted from tape-s-3817-2026-12-05's abrun.c, which ran one compiler.)
#define _GNU_SOURCE
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>

extern char** environ;

#define LINES 8192
#define WORDS 128

typedef struct List List;
struct List
{
    const char* compiler;
    char* text;
    char* directories[LINES];
    char* words[LINES][WORDS];
    int count;
};

static int read_list(List* list, const char* compiler, const char* path)
{
    int ok = 0;
    FILE* file = fopen(path, "r");
    list->compiler = compiler;
    list->text = malloc(1 << 24);
    if (file != NULL && list->text != NULL)
    {
        size_t length = fread(list->text, 1, (1 << 24) - 1, file);
        list->text[length] = 0;
        fclose(file);
        ok = 1;
        char* line_save = NULL;
        for (char* line = strtok_r(list->text, "\n", &line_save); line != NULL && list->count < LINES; line = strtok_r(NULL, "\n", &line_save))
        {
            char* save = NULL;
            list->directories[list->count] = strtok_r(line, "\t", &save);
            list->words[list->count][0] = (char*)compiler;
            int n = 1;
            for (char* word = strtok_r(NULL, "\t", &save); word != NULL && n < WORDS - 1; word = strtok_r(NULL, "\t", &save))
            {
                list->words[list->count][n] = word;
                n += 1;
            }
            list->words[list->count][n] = NULL;
            list->count += 1;
        }
    }
    return ok;
}

static int64_t now_ns(void)
{
    struct timespec time;
    clock_gettime(CLOCK_MONOTONIC, &time);
    return (int64_t)time.tv_sec * 1000000000LL + time.tv_nsec;
}

// One pass over the list: its time, or -1 where a run failed.
static int64_t run_list(const List* list)
{
    int failed = 0;
    const int64_t start = now_ns();
    for (int i = 0; i < list->count && !failed; i += 1)
    {
        posix_spawn_file_actions_t actions;
        posix_spawn_file_actions_init(&actions);
        posix_spawn_file_actions_addchdir_np(&actions, list->directories[i]);
        posix_spawn_file_actions_addopen(&actions, 1, "/dev/null", 1, 0);
        posix_spawn_file_actions_addopen(&actions, 2, "/dev/null", 1, 0);
        pid_t pid = 0;
        int child = 0;
        const int got = posix_spawn(&pid, list->compiler, &actions, NULL, list->words[i], environ);
        failed = got != 0 || waitpid(pid, &child, 0) != pid || !WIFEXITED(child) || WEXITSTATUS(child) != 0;
        if (failed)
        {
            fprintf(stderr, "abrun2: failed: %s %s in %s\n", list->compiler, list->words[i][1], list->directories[i]);
        }
        posix_spawn_file_actions_destroy(&actions);
    }
    const int64_t end = now_ns();
    return failed ? -1 : end - start;
}

static int compare_times(const void* left, const void* right)
{
    const int64_t a = *(const int64_t*)left;
    const int64_t b = *(const int64_t*)right;
    return a < b ? -1 : a > b ? 1 : 0;
}

static int compare_ratios(const void* left, const void* right)
{
    const double a = *(const double*)left;
    const double b = *(const double*)right;
    return a < b ? -1 : a > b ? 1 : 0;
}

int main(int argc, char** argv)
{
    static List lists[2];
    static const char* const names[2] = {"base", "head"};
    int status = argc == 6 && argv[2][0] == '/' && argv[4][0] == '/' ? 0 : 2;
    const int rounds = status == 0 ? atoi(argv[1]) : 0;
    status = status == 0 && rounds > 0 && rounds <= 1000 && read_list(&lists[0], argv[2], argv[3]) && read_list(&lists[1], argv[4], argv[5]) ? 0 : 2;
    static int64_t times[2][1001];
    static double ratios[1001];
    for (int r = 0; status == 0 && r <= rounds; r += 1)
    {
        for (int turn = 0; status == 0 && turn < 2; turn += 1)
        {
            const int l = (turn + r) & 1;
            const int64_t elapsed = run_list(&lists[l]);
            status = elapsed < 0 ? 1 : 0;
            if (status == 0 && r > 0)
            {
                times[l][r - 1] = elapsed;
                printf("round %d %s elapsed_ns %lld\n", r, names[l], (long long)elapsed);
            }
        }
        if (status == 0 && r > 0)
        {
            ratios[r - 1] = (double)times[1][r - 1] / (double)times[0][r - 1];
        }
    }
    int head_faster = 0;
    for (int r = 0; status == 0 && r < rounds; r += 1)
    {
        head_faster += times[1][r] < times[0][r];
    }
    for (int l = 0; status == 0 && l < 2; l += 1)
    {
        qsort(times[l], (size_t)rounds, sizeof(int64_t), compare_times);
        printf("median %s elapsed_ns %lld min %lld max %lld units %d\n", names[l], (long long)times[l][rounds / 2], (long long)times[l][0], (long long)times[l][rounds - 1], lists[l].count);
    }
    if (status == 0)
    {
        qsort(ratios, (size_t)rounds, sizeof(double), compare_ratios);
        printf("ratio head/base median %.4f min %.4f max %.4f head faster in %d of %d rounds\n", ratios[rounds / 2], ratios[0], ratios[rounds - 1], head_faster, rounds);
    }
    if (status == 2)
    {
        fprintf(stderr, "usage: abrun2 ROUNDS /ABSOLUTE/BASE LIST_BASE /ABSOLUTE/HEAD LIST_HEAD\n");
    }
    return status;
}
