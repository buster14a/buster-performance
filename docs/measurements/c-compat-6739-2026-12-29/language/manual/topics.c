/* Index locations in the pinned manuals. Emit anchor labels and technical spellings only.
 * Each line is a locator. A mention, a heading and a distinct required behavior are different things. */
#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    const char* file;
    unsigned first;
    unsigned last;
    const char* area;
} Area;

static const Area areas[] = {
    { "extend.texi", 1390, 1594, "other-target" },
    { "extend.texi", 1595, 1626, "x86" },
    { "extend.texi", 5734, 8773, "other-target" },
    { "extend.texi", 8774, 9784, "x86" },
    { "extend.texi", 9785, 9813, "other-target" },
    { "extend.texi", 10113, 10321, "other-target" },
    { "extend.texi", 10905, 11042, "other-language" },
    { "extend.texi", 11043, 11093, "parallel" },
    { "extend.texi", 12041, 12081, "other-target" },
    { "extend.texi", 12082, 12131, "x86" },
    { "extend.texi", 12132, 12139, "other-target" },
    { "extend.texi", 12623, 12647, "other-target" },
    { "extend.texi", 12648, 12871, "x86" },
    { "extend.texi", 12872, 13010, "other-target" },
    { "extend.texi", 13014, 13039, "other-language" },
    { "extend.texi", 17720, 17763, "other-language" },
    { "extend.texi", 18550, 29058, "other-target" },
    { "extend.texi", 29059, 30887, "x86" },
    { "extend.texi", 30888, 99999, "other-language" },
    { "md.texi", 1240, 1921, "asm" },
    { "md.texi", 4049, 4283, "x86" },
    { "md.texi", 1922, 4485, "other-target" },
    { "md.texi", 1, 99999, "backend" },
    { "cpp.texi", 2538, 2568, "other-language" },
    { "standards.texi", 218, 99999, "other-language" },
    { "invoke.texi", 2410, 2447, "other-language" },
    { "invoke.texi", 2990, 5488, "other-language" },
    { "invoke.texi", 5489, 5612, "parallel" },
    { "invoke.texi", 5613, 12779, "diagnostics" },
    { "invoke.texi", 18277, 18337, "preprocessor" },
    { "invoke.texi", 34823, 37320, "x86" },
    { "invoke.texi", 37321, 37327, "x86-windows" },
    { "invoke.texi", 21146, 37488, "other-target" },
    { "invoke.texi", 37797, 99999, "other-language" },
    { "invoke.texi", 1, 99999, "driver" },
    { "LanguageExtensions.md", 1298, 1310, "other-language" },
    { "LanguageExtensions.md", 1351, 1656, "other-language" },
    { "LanguageExtensions.md", 1724, 1736, "experimental" },
    { "LanguageExtensions.md", 1822, 1825, "experimental" },
    { "LanguageExtensions.md", 1827, 2152, "mixed" },
    { "LanguageExtensions.md", 2210, 2659, "other-language" },
    { "LanguageExtensions.md", 2691, 2910, "other-language" },
    { "LanguageExtensions.md", 2911, 3034, "other-target" },
    { "LanguageExtensions.md", 4137, 4150, "other-target" },
    { "LanguageExtensions.md", 4964, 4996, "other-target" },
    { "LanguageExtensions.md", 5016, 5088, "other-language" },
    { "LanguageExtensions.md", 5231, 5254, "other-language" },
    { "LanguageExtensions.md", 5459, 5493, "x86" },
    { "LanguageExtensions.md", 5255, 5574, "other-target" },
    { "LanguageExtensions.md", 6490, 6511, "other-target" },
    { "UsersManual.md", 109, 1203, "driver" },
    { "UsersManual.md", 4459, 4515, "other-language" },
    { "UsersManual.md", 4516, 4542, "parallel" },
    { "UsersManual.md", 4543, 4986, "other-language" },
    { "UsersManual.md", 4991, 5026, "x86" },
    { "UsersManual.md", 5027, 5060, "other-target" },
    { "UsersManual.md", 5061, 5198, "mixed" },
    { "UsersManual.md", 5199, 5235, "other-target" },
    { "UsersManual.md", 5236, 99999, "clang-cl" },
    { "OpenMPSupport.md", 1, 99999, "parallel" },
};

static int starts(const char* s, const char* prefix)
{
    return strncmp(s, prefix, strlen(prefix)) == 0;
}

static const char* scope(const char* file, unsigned line, const char* name, size_t n)
{
    const char* result = NULL;
    for (size_t i = 0; i + 3 <= n; ++i)
    {
        int c2y = tolower((unsigned char)name[i]) == 'c' && name[i + 1] == '2' &&
                  tolower((unsigned char)name[i + 2]) == 'y';
        if (c2y || (i + 5 <= n && !strncmp(name + i, "gnu2y", 5)))
        {
            result = "experimental";
        }
    }
    for (size_t i = 0; result == NULL && i < sizeof(areas) / sizeof(areas[0]); ++i)
    {
        const Area* a = &areas[i];
        if (a->first <= line && line <= a->last && strcmp(a->file, file) == 0)
        {
            result = a->area;
        }
    }
    if (result == NULL)
    {
        result = starts(file, "cpp") ? "preprocessor" : "general";
    }
    return result;
}

static char* trim(char* s)
{
    while (isspace((unsigned char)*s))
    {
        ++s;
    }
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1]))
    {
        s[--n] = 0;
    }
    return s;
}

static int ident(char c)
{
    return c == '_' || isalnum((unsigned char)c);
}

static void emit(const char* file, unsigned line, unsigned section, const char* kind, const char* value, size_t n)
{
    while (n && isspace((unsigned char)value[n - 1]))
    {
        --n;
    }
    if (n != 0 && n <= 1024)
    {
        printf("%s\t%u\t%u\t%s\t%s\t", file, line, section, kind, scope(file, line, value, n));
        for (size_t i = 0; i < n; ++i)
        {
            char c = value[i];
            putchar(c == '\t' || c == '\n' || c == '\r' ? ' ' : c);
        }
        putchar('\n');
    }
}

static void mentions(const char* file, unsigned line, unsigned section, const char* s)
{
    const char* p = s;
    while (*p)
    {
        if (ident(*p))
        {
            const char* word = p;
            while (ident(*p))
            {
                ++p;
            }
            if ((p - word > 2 && starts(word, "__")) ||
                (p - word > 1 && word[0] == '_' && isupper((unsigned char)word[1])))
            {
                emit(file, line, section, "identifier", word, (size_t)(p - word));
            }
        }
        else
        {
            if (starts(p, "#pragma") && isspace((unsigned char)p[7]))
            {
                const char* q = p + 7;
                for (int j = 0; j < 3; ++j)
                {
                    while (*q == ' ' || *q == '\t')
                    {
                        ++q;
                    }
                    if (!ident(*q))
                    {
                        break;
                    }
                    while (ident(*q))
                    {
                        ++q;
                    }
                }
                while (q > p && isspace((unsigned char)q[-1]))
                {
                    --q;
                }
                emit(file, line, section, "pragma", p, (size_t)(q - p));
            }
            ++p;
        }
    }
}

static int texi_heading(const char* key)
{
    return !strcmp(key, "chapter") || !strcmp(key, "section") || !strcmp(key, "subsection") ||
           !strcmp(key, "subsubsection") || !strcmp(key, "subheading") || !strcmp(key, "subsubheading") ||
           !strcmp(key, "unnumbered") || !strcmp(key, "appendix");
}

static void texi(const char* file, unsigned line, unsigned* section, char* s)
{
    char* q = s + 1;
    while (isalpha((unsigned char)*q))
    {
        ++q;
    }
    if (q != s + 1 && (*q == ' ' || *q == '\t' || *q == '{'))
    {
        char saved = *q;
        *q = 0;
        const char* key = s + 1;
        char* value = trim(q + 1);
        size_t n = strlen(value);
        int heading = texi_heading(key);
        if (heading)
        {
            *section = line;
        }
        if (heading || !strcmp(key, "node") || !strcmp(key, "defmac") || !strcmp(key, "defbuiltin") ||
            !strcmp(key, "defbuiltinx") || !strcmp(key, "deftypefn") || !strcmp(key, "deftypefnx") ||
            (strlen(key) > 5 && !strcmp(key + strlen(key) - 5, "index") && !starts(key, "print") && !starts(key, "sync")))
        {
            if (!strcmp(key, "defbuiltin") || !strcmp(key, "defbuiltinx"))
            {
                if (n && value[n - 1] == '}')
                {
                    --n;
                }
            }
            emit(file, line, *section, key, value, n);
        }
        else if (!strcmp(key, "item") || !strcmp(key, "itemx"))
        {
            /* The first spelling is sufficient to locate a table row. Do not copy explanatory prose. */
            size_t end = strcspn(value, " \t");
            if (starts(value, "#pragma") || starts(value, "@code{#pragma"))
            {
                end = strcspn(value, "({");
                if (starts(value, "@code{"))
                {
                    end = 6 + strcspn(value + 6, "(}");
                }
            }
            emit(file, line, *section, key, value, end);
        }
        *q = saved;
    }
}

static void unescape(char* s)
{
    size_t n = 0;
    for (size_t i = 0; s[i]; ++i)
    {
        if (s[i] == '\\' && s[i + 1] == '_')
        {
            ++i;
        }
        s[n++] = s[i];
    }
    s[n] = 0;
}

static int read_manual(const char* path)
{
    const char* slash = strrchr(path, '/');
    const char* file = slash ? slash + 1 : path;
    int is_texi = strstr(file, ".texi") != NULL;
    int is_rst = strstr(file, ".rst") != NULL;
    FILE* fp = fopen(path, "r");
    int ok = fp != NULL;
    if (ok)
    {
        char* buffer = NULL;
        char* previous = NULL;
        size_t capacity = 0;
        unsigned line = 0;
        unsigned section = 0;
        char fence = 0;
        size_t width = 0;
        while (getline(&buffer, &capacity, fp) >= 0)
        {
            ++line;
            char* s = trim(buffer);
            if (!is_texi)
            {
                unescape(s);
            }
            if (is_texi && *s == '@')
            {
                texi(file, line, &section, s);
            }
            else if (!is_texi && !is_rst)
            {
                if (starts(s, "\x60\x60\x60") || starts(s, "~~~"))
                {
                    size_t w = strspn(s, *s == '~' ? "~" : "\x60");
                    if (!fence)
                    {
                        fence = *s;
                        width = w;
                    }
                    else if (*s == fence && w >= width && !*trim(s + w))
                    {
                        fence = 0;
                    }
                }
                else if (*s == '#' && !fence)
                {
                    size_t depth = strspn(s, "#");
                    if (depth <= 6 && s[depth] == ' ')
                    {
                        section = line;
                        char* name = trim(s + depth);
                        char key[12];
                        snprintf(key, sizeof(key), "h%u", (unsigned)depth);
                        emit(file, line, section, key, name, strlen(name));
                    }
                }
            }
            else if (is_rst)
            {
                size_t len = strlen(s);
                if (len >= 3 && strchr("=-~^*", *s) && previous && *previous)
                {
                    char chars[2] = { *s, 0 };
                    if (strspn(s, chars) == len)
                    {
                        section = line - 1;
                        emit(file, section, section, "heading", previous, strlen(previous));
                    }
                }
                free(previous);
                previous = strdup(s);
                if (!previous)
                {
                    ok = 0;
                    break;
                }
            }
            mentions(file, line, section, s);
        }
        ok = ok && feof(fp) && !ferror(fp) && !fence;
        free(previous);
        free(buffer);
        if (fclose(fp))
        {
            ok = 0;
        }
    }
    if (!ok)
    {
        fprintf(stderr, "failed to read complete manual %s\n", path);
    }
    return ok;
}

int main(int argc, char** argv)
{
    int ok = argc > 1;
    for (int i = 1; ok && i < argc; ++i)
    {
        ok = read_manual(argv[i]);
    }
    return ok && !fflush(stdout) && !ferror(stdout) ? 0 : 1;
}
