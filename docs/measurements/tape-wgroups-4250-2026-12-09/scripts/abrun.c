// abrun COMPILER ROUNDS LIST_A LIST_B: runs every line of LIST_A, then every line of LIST_B, ROUNDS + 1 times (the
// first round a warm-up, not reported), each line a directory and then the compiler's arguments, separated by tabs,
// COMPILER (an absolute path) run in that directory with its output to /dev/null. Prints each counted round's time of
// each list (elapsed_ns), and the median of each; exits 1 if any run fails or exits otherwise than 0.
// (#3817's step 2: -S on the tape path against the full pipeline's, on the 9700X under its lock.)
#define _GNU_SOURCE
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>

extern char** environ;

#define LINES 4096
#define WORDS 128

typedef struct List List;
struct List
{
    char* text;
    char* directories[LINES];
    char* words[LINES][WORDS];
    int count;
};

static int read_list(List* list, const char* compiler, const char* path)
{
    int ok = 0;
    FILE* file = fopen(path, "r");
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
static int64_t run_list(const List* list, const char* compiler)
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
        const int got = posix_spawn(&pid, compiler, &actions, NULL, list->words[i], environ);
        failed = got != 0 || waitpid(pid, &child, 0) != pid || !WIFEXITED(child) || WEXITSTATUS(child) != 0;
        if (failed)
        {
            fprintf(stderr, "abrun: failed: %s in %s\n", list->words[i][1], list->directories[i]);
        }
        posix_spawn_file_actions_destroy(&actions);
    }
    const int64_t end = now_ns();
    return failed ? -1 : end - start;
}

static int compare(const void* left, const void* right)
{
    const int64_t a = *(const int64_t*)left;
    const int64_t b = *(const int64_t*)right;
    return a < b ? -1 : a > b ? 1 : 0;
}

int main(int argc, char** argv)
{
    static List lists[2];
    int status = argc == 5 && argv[1][0] == '/' ? 0 : 2;
    const int rounds = status == 0 ? atoi(argv[2]) : 0;
    status = status == 0 && rounds > 0 && rounds <= 1000 && read_list(&lists[0], argv[1], argv[3]) && read_list(&lists[1], argv[1], argv[4]) ? 0 : 2;
    int64_t times[2][1001];
    for (int r = 0; status == 0 && r <= rounds; r += 1)
    {
        for (int l = 0; status == 0 && l < 2; l += 1)
        {
            const int64_t elapsed = run_list(&lists[l], argv[1]);
            status = elapsed < 0 ? 1 : 0;
            if (status == 0 && r > 0)
            {
                times[l][r - 1] = elapsed;
                printf("round %d %s elapsed_ns %lld\n", r, l == 0 ? "A" : "B", (long long)elapsed);
            }
        }
    }
    for (int l = 0; status == 0 && l < 2; l += 1)
    {
        qsort(times[l], (size_t)rounds, sizeof(int64_t), compare);
        printf("median %s elapsed_ns %lld units %d\n", l == 0 ? "A" : "B", (long long)times[l][rounds / 2], lists[l].count);
    }
    if (status == 2)
    {
        fprintf(stderr, "usage: abrun /ABSOLUTE/COMPILER ROUNDS LIST_A LIST_B\n");
    }
    return status;
}
