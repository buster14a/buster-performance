// Makes a Jolt program N times as large: replicate FILE.jt N > OUT.jt
// Every copy has its own names for functions and structures, as a larger program would. Foreign functions and the three
// structures that they take stay single. The new main calls every copy's main, so all of them are reachable and compiled.
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char* text;
static size_t size;
static char* names[4096];
static int names_count;

static bool shared(const char* s, size_t n)
{
    return (n == 6 && !memcmp(s, "Status", 6)) || (n == 6 && !memcmp(s, "Kevent", 6)) || (n == 8 && !memcmp(s, "Timespec", 8));
}

static bool own(const char* s, size_t n)
{
    bool result = false;
    for (int i = 0; i < names_count && !result; i += 1)
    {
        result = strlen(names[i]) == n && memcmp(names[i], s, n) == 0;
    }
    return result;
}

static size_t word(size_t i)
{
    size_t n = 0;
    while (i + n < size && (isalnum((unsigned char)text[i + n]) || text[i + n] == '_'))
    {
        n += 1;
    }
    return n;
}

int main(int argc, char** argv)
{
    if (argc != 3)
    {
        return 2;
    }
    FILE* file = fopen(argv[1], "rb");
    fseek(file, 0, SEEK_END);
    size = (size_t)ftell(file);
    rewind(file);
    text = calloc(1, size + 1);
    if (fread(text, 1, size, file) != size)
    {
        return 1;
    }
    int count = atoi(argv[2]);
    for (char* line = text; line; line = strchr(line, '\n') ? strchr(line, '\n') + 1 : NULL)
    {
        size_t skip = !strncmp(line, "fn ", 3) ? 3 : !strncmp(line, "struct ", 7) ? 7 : 0;
        if (skip)
        {
            size_t n = word((size_t)(line - text) + skip);
            if (!shared(line + skip, n))
            {
                names[names_count++] = strndup(line + skip, n);
            }
        }
    }
    // The renamed places, found once.
    static bool renamed[1 << 20];
    for (size_t i = 0; i < size;)
    {
        size_t n = 1;
        if (text[i] == '"')
        {
            for (; text[i + n] != '"'; n += 1)
            {
                n += text[i + n] == '\\';
            }
            n += 1;
        }
        else if (text[i] == '/' && text[i + 1] == '/')
        {
            n = strcspn(text + i, "\n");
        }
        else if (isalnum((unsigned char)text[i]) || text[i] == '_')
        {
            n = word(i);
            renamed[i + n] = own(text + i, n);
        }
        i += n;
    }
    for (int copy = 0; copy < count; copy += 1)
    {
        bool skipping = false;
        bool foreign = false;
        for (size_t i = 0; i < size; i += 1)
        {
            if (i == 0 || text[i - 1] == '\n')
            {
                foreign = !strncmp(text + i, "extern fn", 9) || !strncmp(text + i, "@symbol", 7);
                size_t n = !strncmp(text + i, "struct ", 7) ? word(i + 7) : 0;
                skipping = copy > 0 && (foreign || (n && shared(text + i + 7, n)) || (skipping && !foreign && text[i] == ' ') || (skipping && text[i] == '}'));
            }
            if (renamed[i] && !skipping)
            {
                printf("_%d", copy);
            }
            if (!skipping)
            {
                putchar(text[i]);
            }
        }
    }
    printf("\nfn main(argc: i32, argv: *str) -> i32 {\n    if argc > 1000 {\n");
    for (int copy = 1; copy < count; copy += 1)
    {
        printf("        main_%d(argc, argv);\n", copy);
    }
    printf("    }\n    return main_0(argc, argv);\n}\n");
    return 0;
}
