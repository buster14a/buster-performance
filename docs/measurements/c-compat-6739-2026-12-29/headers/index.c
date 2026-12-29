// Read declaration and macro metadata for one x86-64 header profile.
// GCC input is -aux-info. Clang input is the table produced by clang-index.c.
// The other input is -E -dD for the same translation at the same optimization.
#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    char *file;
    char *name;
    unsigned line;
    unsigned seen;
    unsigned next;
} Decl;

static Decl decl[32000];
static unsigned head[65536], count;
static char target[32][256];
static unsigned level;
static char attribute[256], deps[8192], filename[512];
static unsigned lineno, width;
static FILE *api, *macro, *meta;
static const char *root;
static size_t prefix;

static void fail(const char *msg)
{
    fprintf(stderr, "%s at %s:%u\n", msg, filename, lineno);
    exit(1);
}

static FILE *open_file(const char *path, const char *mode)
{
    FILE *f = fopen(path, mode);
    if (!f)
    {
        perror(path);
        exit(1);
    }
    return f;
}

static int ident(int c)
{
    return isalnum((unsigned char)c) || c == '_';
}

static unsigned key(const char *file, unsigned line)
{
    unsigned h = line;
    for (; *file; ++file) h = h * 33 + (unsigned char)*file;
    return h & 65535;
}

static const char *resource(const char *path)
{
    return !strncmp(path, root, prefix) && path[prefix] == '/' ? path + prefix + 1 : NULL;
}

static void record(const char *name, const char *file, unsigned line)
{
    unsigned h = key(file, line);
    if (++count >= sizeof(decl) / sizeof(*decl)) fail("declaration capacity");
    decl[count] = (Decl){ strdup(file), strdup(name), line, 0, head[h] };
    if (!decl[count].file || !decl[count].name) fail("allocation");
    head[h] = count;
}

static void gcc_decl(char *line)
{
    if (strncmp(line, "/* ", 3)) fail("aux row");
    char *file = line + 3;
    char *colon = strchr(file, ':');
    if (!colon) fail("aux path");
    *colon++ = 0;
    const char *src = resource(file);
    if (!src) return;
    unsigned num = (unsigned)strtoul(colon, NULL, 10);
    char *sig = strstr(colon, "*/ extern ");
    if (!sig) sig = strstr(colon, "*/ static ");
    if (!sig || !num) fail("aux signature");
    sig += strlen("*/ extern ");
    char *paren = strstr(sig, " (");
    char *end = strchr(sig, ';');
    if (!paren || !end || end <= paren) fail("aux arguments");
    *end = 0;
    char *name = paren;
    while (name != sig && ident(name[-1])) --name;
    if (name == paren) fail("aux name");
    *paren = 0;
    record(name, src, num);
    fprintf(api, "%s\tfunction\t%s:%u\t", name, src, num);
    *paren = ' ';
    fprintf(api, "%s\n", sig);
}

static void clang_decl(char *line)
{
    if (!strncmp(line, "name\tkind\t", 10)) return;
    fputs(line, api);
    char *name = strtok(line, "\t");
    char *kind = strtok(NULL, "\t");
    char *file = strtok(NULL, "\t");
    if (!name || !kind || !file) fail("clang row");
    if (!strcmp(kind, "function"))
    {
        char *colon = strrchr(file, ':');
        if (!colon) fail("clang path");
        *colon++ = 0;
        record(name, file, (unsigned)strtoul(colon, NULL, 10));
    }
}

static void dependencies(const char *p)
{
    while ((p = strstr(p, "__builtin_")))
    {
        const char *q = p + 10;
        while (ident(*q)) ++q;
        size_t used = strlen(deps), len = (size_t)(q - p);
        if (len + used + 2 > sizeof(deps)) fail("dependency capacity");
        if (used) deps[used++] = ',';
        memcpy(deps + used, p, len);
        deps[used + len] = 0;
        p = q;
    }
}

static void quoted(char *to, const char *s)
{
    const char *q = strchr(s, '"');
    const char *end = q ? strchr(++q, '"') : NULL;
    if (!end || end - q >= 256) fail("target string");
    memcpy(to, q, (size_t)(end - q));
    to[end - q] = 0;
}

static int pragma(const char *line)
{
    if (strncmp(line, "#pragma GCC ", 12)) return 0;
    line += 12;
    if (!strncmp(line, "push_options", 12))
    {
        if (level + 1 >= 32) fail("option stack");
        memcpy(target[level + 1], target[level], sizeof(target[0]));
        ++level;
    }
    else if (!strncmp(line, "pop_options", 11))
    {
        if (!level) fail("unbalanced pop");
        --level;
    }
    else if (!strncmp(line, "target", 6)) quoted(target[level], line);
    else if (!strncmp(line, "reset_options", 13)) target[level][0] = 0;
    return 1;
}

static void definition(char *line)
{
    char *start = line + 8;
    char *p = start;
    while (ident(*p)) ++p;
    if (p == start) fail("macro name");
    int function = *p == '(';
    char *end = function ? strchr(p, ')') : p;
    if (!end) fail("macro parameters");
    end += function;
    fprintf(macro, "%.*s\t%s\t%s:%u\t%.*s\t", (int)(p - start), start,
        function ? "macro" : "object", filename, lineno, (int)(end - start), start);
    char saved[sizeof(deps)];
    strcpy(saved, deps);
    deps[0] = 0;
    dependencies(end);
    fprintf(macro, "%s\t%s\n", target[level][0] ? target[level] : "-", deps[0] ? deps : "-");
    strcpy(deps, saved);
}

static void emit(unsigned n, const char *state)
{
    const char *isa = attribute[0] ? attribute : target[level];
    fprintf(meta, "%s\t%s:%u\t%s\t%s\t%u\t%s\n", decl[n].name, decl[n].file, decl[n].line,
        state, isa[0] ? isa : "-", width, deps[0] ? deps : "-");
    ++decl[n].seen;
    deps[0] = 0;
    attribute[0] = 0;
    width = 0;
}

// Preprocessed source has line markers for includes. Match a function only at
// the indexed definition location. Leave any unrecognized location explicit.
static void scan(FILE *pp)
{
    char *line = NULL;
    size_t size = 0;
    unsigned current = 0, braces = 0;
    int entered = 0;
    while (getline(&line, &size, pp) >= 0)
    {
        if (!strncmp(line, "# ", 2) && isdigit((unsigned char)line[2]))
        {
            char path[2048];
            if (sscanf(line, "# %u \"%2047[^\"]\"", &lineno, path) != 2) fail("line marker");
            const char *src = resource(path);
            if (src && strlen(src) >= sizeof(filename)) fail("header length");
            strcpy(filename, src ? src : "");
            continue;
        }
        if (pragma(line))
        {
            ++lineno;
            continue;
        }
        if (filename[0] && !strncmp(line, "#define ", 8)) definition(line);
        else if (filename[0] && line[0] != '#')
        {
            const char *p = strstr(line, "__target__(");
            if (p) quoted(attribute, p);
            p = strstr(line, "__min_vector_width__(");
            if (p) width = (unsigned)strtoul(p + strlen("__min_vector_width__("), NULL, 10);
            if (!current)
            {
                unsigned n = head[key(filename, lineno)];
                for (; n; n = decl[n].next)
                {
                    if (lineno == decl[n].line && !strcmp(filename, decl[n].file) &&
                        strstr(line, decl[n].name))
                    {
                        current = n;
                        break;
                    }
                }
            }
            if (current)
            {
                dependencies(line);
                for (p = line; *p; ++p)
                {
                    if (*p == '{')
                    {
                        ++braces;
                        entered = 1;
                    }
                    else if (*p == '}')
                    {
                        if (!braces) fail("brace depth");
                        --braces;
                    }
                }
                if (!braces && (entered || strchr(line, ';')))
                {
                    emit(current, entered ? "body" : "declaration");
                    current = 0;
                    entered = 0;
                }
            }
            else if (strchr(line, ';') || strchr(line, '}'))
            {
                attribute[0] = 0;
                width = 0;
            }
        }
        ++lineno;
    }
    free(line);
    if (braces || current || level || ferror(pp)) fail("incomplete preprocessing");
    attribute[0] = 0;
    width = 0;
    for (unsigned i = 1; i <= count; ++i)
    {
        if (!decl[i].seen) emit(i, "unresolved");
        free(decl[i].name);
        free(decl[i].file);
    }
}

int main(int argc, char **argv)
{
    if (argc != 8 || (strcmp(argv[1], "gcc") && strcmp(argv[1], "clang")))
    {
        fputs("usage: index gcc|clang ROOT DECL PP API MACROS FEATURES\n", stderr);
        return 2;
    }
    root = argv[2];
    prefix = strlen(root);
    FILE *d = open_file(argv[3], "r");
    FILE *pp = open_file(argv[4], "r");
    api = open_file(argv[5], "w");
    macro = open_file(argv[6], "w");
    meta = open_file(argv[7], "w");
    fputs("name\tkind\tsource\ttype\n", api);
    fputs("name\tkind\tsource\tform\ttarget_context\tbuiltin_mentions\n", macro);
    fputs("name\tsource\tmatch\ttarget_context\tmin_vector_width\tbuiltin_mentions\n", meta);
    char *s = NULL;
    size_t capacity = 0;
    while (getline(&s, &capacity, d) >= 0)
    {
        if (!strcmp(argv[1], "gcc")) gcc_decl(s);
        else clang_decl(s);
    }
    free(s);
    if (ferror(d) || !count) fail("declarations");
    scan(pp);
    return fclose(d) || fclose(pp) || fclose(api) || fclose(macro) || fclose(meta);
}
