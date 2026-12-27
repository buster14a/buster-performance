// Independent recount of the bytes actually fed to each compiler. Preprocessed
// C has no directives or comments. Recognize pp numbers and quoted tokens,
// including prefixes. Find a definition by its name in the selection file.
// For C windows follow census.py: skip (and separately charge) statements
// wider than 64. No skipped tokens are permitted in Buster.
#include <ctype.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

typedef struct Counts Counts;
struct Counts
{
    size_t bytes;
    unsigned tokens;
    unsigned definitions;
    unsigned bodies;
    unsigned functions;
    unsigned windows;
    unsigned skipped;
    unsigned over;
};
enum
{
    MAX_BYTES = 32 << 20,
    MAX_FUNCTIONS = 8192
};
static char text[MAX_BYTES + 8];
static char name[MAX_FUNCTIONS][64];
static char path[512];
static void check(bool ok, const char* s)
{
    if (!ok)
    {
        fprintf(stderr, "count: %s %s\n", path, s);
        exit(2);
    }
}
static FILE* open_input(const char* set, const char* unit, const char* suffix)
{
    int len = snprintf(path, sizeof(path), "%s/%s%s", set, unit, suffix);
    check(len > 0 && (size_t)len < sizeof(path), "name");
    FILE* f = fopen(path, "rb");
    check(f != NULL, "open");
    return f;
}
static bool eq(const char* s, const char* end, const char* key)
{
    return (size_t)(end - s) == strlen(key) && !memcmp(s, key, (size_t)(end - s));
}
static const char* lex(const char* s, bool b)
{
    const char* p = s;
    if (!b && *p && strchr("LuU", *p))
    {
        int n = p[0] == 'u' && p[1] == '8' ? 2 : 1;
        if (p[n] == '\'' || p[n] == '"')
        {
            p += n;
        }
    }
    if (*p == '"' || *p == '\'')
    {
        char quote = *p++;
        while (*p && *p != quote)
        {
            if (*p == '\\')
            {
                ++p;
            }
            check(*p != 0, "escape");
            ++p;
        }
        check(*p == quote, "quote");
        ++p;
    }
    else if (isalpha((unsigned char)*p) || *p == '_')
    {
        do
        {
            ++p;
        } while (isalnum((unsigned char)*p) || *p == '_');
    }
    else if (isdigit(*p) || (*p == '.' && isdigit(p[1])))
    {
        ++p;
        while (isalnum((unsigned char)*p) || *p == '_' || *p == '.' || ((*p == '+' || *p == '-') && strchr("eEpP", p[-1])))
        {
            if (b && *p == '.' && p[1] == '.')
            {
                break;
            }
            ++p;
        }
    }
    else
    {
        char c = *p++;
        if (!b && c == '.' && p[0] == '.' && p[1] == '.')
        {
            p += 2;
        }
        else if ((c == '<' || c == '>') && *p == c)
        {
            ++p;
            if (*p == '=')
            {
                ++p;
            }
        }
        else if ((*p == '=' && strchr("<>=!+-*/%&^|", c)) || (b && c == '=' && *p == '>') || (b && c == '.' && *p == '.') ||
                 (!b && ((c == '-' && *p == '>') || (*p == c && strchr("+-&|", c)))))
        {
            ++p;
        }
    }
    return p;
}
static void scan(Counts* c, const char* set, const char* unit, const char* suffix, int n, bool b)
{
    FILE* f = open_input(set, unit, suffix);
    size_t size = fread(text, 1, MAX_BYTES, f);
    check(feof(f) && size > 0, "file size");
    fclose(f);
    c->bytes += size;
    memset(text + size, 0, 8);
    unsigned start = c->tokens, statement = 0, used = 0;
    int braces = 0, parens = 0, aggregate = 0, found = 0;
    bool matched = false, in = false, label = false, control = false;
    char previous = 0;
    const char* p = text;
    while (*p)
    {
        if (isspace((unsigned char)*p))
        {
            ++p;
            continue;
        }
        const char* s = p;
        p = lex(p, b);
        char op = p == s + 1 ? *s : 0;
        ++c->tokens;
        if (!braces && !parens && found < n && s[0] == 'b' && s[1] == '_' && eq(s + 2, p, name[found]))
        {
            matched = true;
        }
        if (op == '(' || op == '[')
        {
            ++parens;
        }
        if (op == ')' || op == ']')
        {
            --parens;
        }
        if (op == '{')
        {
            ++braces;
        }
        if (op == '}')
        {
            --braces;
        }
        check(braces >= 0 && parens >= 0, "delimiters");
        if (in && !braces)
        {
            check(!statement && !aggregate, "body end");
            c->definitions += c->tokens - start;
            c->windows += used > 0;
            ++c->functions;
            ++found;
            used = 0;
            matched = false;
            in = false;
            start = c->tokens;
        }
        else if (in)
        {
            ++c->bodies;
            if (!statement)
            {
                label = !b && (eq(s, p, "case") || eq(s, p, "default"));
                control = eq(s, p, "if") || eq(s, p, "else") || eq(s, p, "while") || eq(s, p, "for") || eq(s, p, "switch");
            }
            ++statement;
            bool ending = false;
            if (op == '{')
            {
                if (!b && (aggregate || parens || previous == '=' || previous == ',' || (previous == ')' && !control)))
                {
                    ++aggregate;
                }
                else
                {
                    ending = true;
                }
            }
            else if (op == '}')
            {
                if (aggregate)
                {
                    --aggregate;
                }
                else
                {
                    ending = true;
                }
            }
            else if (!parens && !aggregate && (op == ';' || (label && op == ':')))
            {
                ending = true;
            }
            if (ending)
            {
                if (statement > 64)
                {
                    check(!b, "long Buster statement");
                    ++c->over;
                    c->skipped += statement;
                }
                else
                {
                    if (used + statement > 64)
                    {
                        used = 0;
                        ++c->windows;
                    }
                    used += statement;
                }
                statement = 0;
            }
        }
        else if (matched && braces == 1 && op == '{')
        {
            in = true;
        }
        else if (!braces && !parens && (op == ';' || (b && op == '}')))
        {
            start = c->tokens;
            matched = false;
        }
        previous = op;
    }
    if (found != n)
    {
        fprintf(stderr, "found %d/%d, expected %s\n", found, n, name[found]);
    }
    check(!in && !braces && !parens && found == n, "definition selection");
}
int main(int argc, char** argv)
{
    const char* formats[] = {".orig.c", ".bbb", ".plain.c", ".checked.c"};
    puts("set\tarm\tfunctions\tbytes\ttokens\tdefinitions\tbodies\twindows\tover64\tskipped\tfill_pct");
    for (int j = 1; j < argc; ++j)
    {
        Counts total[4] = {0};
        FILE* files = open_input(argv[j], "list", "");
        char unit[8];
        int n;
        while (fscanf(files, "%7s%d", unit, &n) == 2)
        {
            check(n > 0 && n < MAX_FUNCTIONS, "count");
            FILE* ids = open_input(argv[j], unit, ".ids");
            for (int i = 0; i < n; ++i)
            {
                check(fscanf(ids, "%*u%63s%*u%*u%*u%*u", name[i]) == 1, "ids");
            }
            fclose(ids);
            for (unsigned k = 0; k < 4; ++k)
            {
                scan(&total[k], argv[j], unit, formats[k], n, k == 1);
            }
        }
        check(feof(files), "list");
        fclose(files);
        for (unsigned k = 0; k < 4; ++k)
        {
            Counts c = total[k];
            printf("%s\t%s\t%u\t%zu\t%u\t%u\t%u\t%u\t%u\t%u\t%.3f\n", argv[j], formats[k] + 1, c.functions, c.bytes, c.tokens, c.definitions, c.bodies,
                   c.windows, c.over, c.skipped, c.windows ? 100.0 * (c.bodies - c.skipped) / (64 * c.windows) : 0.0);
        }
    }
    return 0;
}
