/* kt_ibs_share ADDRESSES SAMPLES: share of precise samples, in the arm's own clang-23/lld,
   that land on an AVX-512 instruction (ADDRESSES from kt_avx512_census) or in a function
   that contains one. SAMPLES: perf script --no-demangle -F comm,dso,sym,symoff. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    char **items;
    size_t count;
    size_t capacity;
} StringList;

static void list_push(StringList *list, const char *text)
{
    if (list->count == list->capacity)
    {
        list->capacity = list->capacity != 0 ? list->capacity * 2 : 4096;
        list->items = realloc(list->items, list->capacity * sizeof(char *));
    }
    list->items[list->count] = strdup(text);
    list->count += 1;
}

static int compare_strings(const void *a, const void *b)
{
    return strcmp(*(char *const *)a, *(char *const *)b);
}

static int list_has(const StringList *list, const char *key)
{
    return bsearch(&key, list->items, list->count, sizeof(char *), compare_strings) != NULL;
}

int main(int argc, char **argv)
{
    int result = 1;
    FILE *addresses = argc == 3 ? fopen(argv[1], "r") : NULL;
    FILE *samples = argc == 3 ? fopen(argv[2], "r") : NULL;
    if (addresses != NULL && samples != NULL)
    {
        StringList exact = {0};
        StringList functions = {0};
        char line[4096];
        while (fgets(line, sizeof(line), addresses) != NULL)
        {
            line[strcspn(line, "\n")] = 0;
            list_push(&exact, line);
            char *plus = strrchr(line, '+');
            if (plus != NULL)
            {
                *plus = 0;
                list_push(&functions, line);
            }
        }
        qsort(exact.items, exact.count, sizeof(char *), compare_strings);
        qsort(functions.items, functions.count, sizeof(char *), compare_strings);
        unsigned long all = 0;
        unsigned long own = 0;
        unsigned long hit_exact = 0;
        unsigned long hit_function = 0;
        while (fgets(line, sizeof(line), samples) != NULL)
        {
            all += 1;
            if (strstr(line, "/clang-23)") != NULL || strstr(line, "/lld)") != NULL)
            {
                own += 1;
                char *token = strtok(line, " \t\n");
                while (token != NULL && strstr(token, "+0x") == NULL)
                {
                    token = strtok(NULL, " \t\n");
                }
                if (token != NULL)
                {
                    if (list_has(&exact, token))
                    {
                        hit_exact += 1;
                    }
                    *strrchr(token, '+') = 0;
                    if (list_has(&functions, token))
                    {
                        hit_function += 1;
                    }
                }
            }
        }
        printf("samples %lu, in clang-23/lld %lu\n", all, own);
        printf("on an AVX-512 instruction:        %lu (%.3f%%)\n", hit_exact, own != 0 ? 100.0 * hit_exact / own : 0.0);
        printf("in a function with AVX-512 code:  %lu (%.3f%%)\n", hit_function, own != 0 ? 100.0 * hit_function / own : 0.0);
        result = 0;
    }
    return result;
}
