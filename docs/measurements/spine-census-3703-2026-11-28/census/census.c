// The spine's census (buster#3703): what the direct path's front did, unit by unit, read from the events a census build
// of c_direct writes (patches/c_direct-census.diff, BUSTER_DIRECT_CENSUS), against the units' own bytes. For the
// redesign's step 4 (docs/direct-path-redesign.md, "The spine, and what a task cannot do alone"): the stretches of text
// between directive lines that a lane would read alone, and every case where one of them could not be read alone.
//
//   census MANIFEST OUT_DIRECTORY
//
// MANIFEST has a line a unit: TAG<TAB>UNIT<TAB>EVENTS, the events' file (absent where the driver never asked the direct
// path, which a unit's options decide). OUT_DIRECTORY receives units.tsv (a line a unit), summary.txt (by tag, then
// for all of them), stretches.tsv (a line a stretch of text, for the distributions) and cases.txt (each case found,
// with its place and its text).
//
// Scalar and plain on purpose: it is a census, not a kernel.
#define _GNU_SOURCE
#include <inttypes.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

// c_direct_lex.c's numbers (main 96d3052): the directives' kinds (FPP_KW_*) and the stream's punctuators (FTOK_*).
enum
{
    KW_IF = 1,
    KW_IFDEF = 2,
    KW_IFNDEF = 3,
    KW_ELIF = 4,
    KW_ELSE = 5,
    KW_ENDIF = 6,
    KW_DEFINE = 7,
    KW_UNDEF = 8,
    KW_INCLUDE = 9,
    KW_INCLUDE_NEXT = 10,
    KW_LINE = 11,
    KW_PRAGMA = 12,
    KW_LINE_MACRO = 19,
    KW_FILE_MACRO = 20,
    KW_COUNTER_MACRO = 21,
    KW_DATE_MACRO = 22,
    KW_TIME_MACRO = 23,
    KW_BASE_FILE_MACRO = 24,
    KW_INCLUDE_LEVEL_MACRO = 25,
    KW_SIMPLE_DEFINES = 255,
};
enum
{
    TOK_IDENT = 1,
    TOK_LPAREN = 6,
    TOK_RPAREN = 7,
    TOK_LBRACE = 8,
    TOK_RBRACE = 9,
    TOK_LBRACKET = 10,
    TOK_RBRACKET = 11,
    TOK_SEMI = 12,
    TOK_COMMA = 13,
    TOK_ASSIGN = 41,
};

#define CLASSES 3 // 0 the main file, 1 a header, 2 the predefines and -D
static const char* const class_names[CLASSES] = { "main", "headers", "predefines" };

// ---------------------------------------------------------------------------------------------------------------------
// Files' bytes, mapped once a run

typedef struct Text Text;
struct Text
{
    char* path;
    const uint8_t* bytes;
    uint64_t size;
};
static Text* texts;
static uint32_t text_count;
static uint32_t text_cap;

static const Text* text_of(const char* path)
{
    const Text* found = NULL;
    for (uint32_t i = 0; i < text_count && found == NULL; i += 1)
    {
        if (strcmp(texts[i].path, path) == 0)
        {
            found = texts + i;
        }
    }
    if (found == NULL)
    {
        if (text_count == text_cap)
        {
            text_cap = text_cap == 0 ? 1024u : text_cap * 2u;
            texts = realloc(texts, (size_t)text_cap * sizeof(Text));
        }
        Text* t = texts + text_count;
        text_count += 1u;
        t->path = strdup(path);
        t->bytes = NULL;
        t->size = 0;
        const int fd = path[0] == '<' ? -1 : open(path, O_RDONLY);
        struct stat st;
        if (fd >= 0 && fstat(fd, &st) == 0 && st.st_size > 0)
        {
            void* const m = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
            if (m != MAP_FAILED)
            {
                t->bytes = m;
                t->size = (uint64_t)st.st_size;
            }
        }
        if (fd >= 0)
        {
            close(fd);
        }
        found = t;
    }
    return found;
}

static bool is_space(uint8_t c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v';
}

static bool is_ident(uint8_t c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '$' || c >= 0x80;
}

// The start of the line whose '#' is at `at`.
static uint64_t line_start(const Text* t, uint64_t at)
{
    uint64_t p = at;
    while (p > 0 && t->bytes[p - 1u] != '\n')
    {
        p -= 1u;
    }
    return p;
}

// A directive's end as the front left it: past the newline that ends its last line.
static uint64_t past_newline(const Text* t, uint64_t at)
{
    return at < t->size && t->bytes[at] == '\n' ? at + 1u : at;
}

static uint64_t line_of(const Text* t, uint64_t at)
{
    uint64_t line = 1;
    for (uint64_t p = 0; p < at && p < t->size; p += 1)
    {
        line += t->bytes[p] == '\n' ? 1u : 0u;
    }
    return line;
}

static uint64_t newlines(const Text* t, uint64_t a, uint64_t b)
{
    uint64_t n = 0;
    for (uint64_t p = a; p < b && p < t->size; p += 1)
    {
        n += t->bytes[p] == '\n' ? 1u : 0u;
    }
    return n;
}

// Past the blanks, comments and line splices at `p`; `*crossed_line` is set where a newline is passed.
static uint64_t skip_blank(const Text* t, uint64_t p, uint64_t end, bool* crossed_line)
{
    const uint8_t* s = t->bytes;
    bool more = true;
    while (more && p < end)
    {
        if (is_space(s[p]))
        {
            p += 1u;
        }
        else if (s[p] == '\n')
        {
            *crossed_line = true;
            p += 1u;
        }
        else if (s[p] == '\\' && p + 1u < end && s[p + 1u] == '\n')
        {
            p += 2u;
        }
        else if (s[p] == '/' && p + 1u < end && s[p + 1u] == '*')
        {
            p += 2u;
            while (p + 1u < end && !(s[p] == '*' && s[p + 1u] == '/'))
            {
                *crossed_line = *crossed_line || s[p] == '\n';
                p += 1u;
            }
            p = p + 2u <= end ? p + 2u : end;
        }
        else if (s[p] == '/' && p + 1u < end && s[p + 1u] == '/')
        {
            while (p < end && s[p] != '\n')
            {
                p += (s[p] == '\\' && p + 1u < end && s[p + 1u] == '\n') ? 2u : 1u;
            }
        }
        else
        {
            more = false;
        }
    }
    return p;
}

// One raw token at `p` (not a blank): its end.
static uint64_t raw_token(const Text* t, uint64_t p, uint64_t end)
{
    const uint8_t* s = t->bytes;
    const uint8_t c = s[p];
    uint64_t q = p + 1u;
    bool literal = c == '"' || c == '\'';
    if (!literal && (c == 'L' || c == 'u' || c == 'U'))
    {
        uint64_t r = p + 1u;
        if (c == 'u' && r < end && s[r] == '8')
        {
            r += 1u;
        }
        if (r < end && (s[r] == '"' || s[r] == '\''))
        {
            literal = true;
            q = r + 1u;
        }
    }
    if (literal)
    {
        const uint8_t quote = s[q - 1u];
        while (q < end && s[q] != quote && s[q] != '\n')
        {
            q += s[q] == '\\' && q + 1u < end ? 2u : 1u;
        }
        q = q < end && s[q] == quote ? q + 1u : q;
    }
    else if (is_ident(c) && !(c >= '0' && c <= '9'))
    {
        while (q < end && is_ident(s[q]))
        {
            q += 1u;
        }
    }
    else if ((c >= '0' && c <= '9') || (c == '.' && q < end && s[q] >= '0' && s[q] <= '9'))
    {
        while (q < end && (is_ident(s[q]) || s[q] == '.' ||
                           ((s[q] == '+' || s[q] == '-') && (s[q - 1u] == 'e' || s[q - 1u] == 'E' || s[q - 1u] == 'p' || s[q - 1u] == 'P'))))
        {
            q += 1u;
        }
    }
    else
    {
        static const char* const three[] = { "<<=", ">>=", "...", "%:%:" };
        static const char* const two[] = { "->", "++", "--", "<<", ">>", "<=", ">=", "==", "!=", "&&", "||", "*=", "/=", "%=", "+=",
                                           "-=", "&=", "^=", "|=", "##", "<:", ":>", "<%", "%>", "%:" };
        bool matched = false;
        for (uint32_t i = 0; i < sizeof(three) / sizeof(three[0]) && !matched; i += 1)
        {
            const size_t n = strlen(three[i]);
            if (p + n <= end && memcmp(s + p, three[i], n) == 0)
            {
                q = p + n;
                matched = true;
            }
        }
        for (uint32_t i = 0; i < sizeof(two) / sizeof(two[0]) && !matched; i += 1)
        {
            if (p + 2u <= end && memcmp(s + p, two[i], 2) == 0)
            {
                q = p + 2u;
                matched = true;
            }
        }
    }
    return q;
}

static uint64_t raw_tokens(const Text* t, uint64_t a, uint64_t b)
{
    uint64_t n = 0;
    bool crossed = false;
    uint64_t p = skip_blank(t, a, b, &crossed);
    while (p < b)
    {
        p = raw_token(t, p, b);
        n += 1u;
        p = skip_blank(t, p, b, &crossed);
    }
    return n;
}

// A call's ')' from its name at `name`: past the '(' and the tokens between, by their parentheses. 0 where none is
// found before `limit`.
static uint64_t call_end(const Text* t, uint64_t name, uint64_t limit)
{
    bool crossed = false;
    uint64_t p = name;
    while (p < limit && is_ident(t->bytes[p]))
    {
        p += 1u;
    }
    p = skip_blank(t, p, limit, &crossed);
    uint64_t end = 0;
    if (p < limit && t->bytes[p] == '(')
    {
        uint32_t depth = 0;
        while (p < limit && end == 0)
        {
            const uint64_t q = raw_token(t, p, limit);
            if (q == p + 1u && t->bytes[p] == '(')
            {
                depth += 1u;
            }
            else if (q == p + 1u && t->bytes[p] == ')')
            {
                depth -= 1u;
                end = depth == 0 ? q : 0u;
            }
            p = skip_blank(t, q, limit, &crossed);
        }
    }
    return end;
}

// A line of the text around `at`, for a case's listing.
static void snippet(FILE* out, const Text* t, uint64_t at)
{
    if (t->bytes == NULL || at >= t->size)
    {
        fputs("(no text)", out);
        return;
    }
    uint64_t a = line_start(t, at);
    uint64_t b = at;
    while (b < t->size && t->bytes[b] != '\n' && b - a < 160u)
    {
        b += 1u;
    }
    fputc('`', out);
    for (uint64_t p = a; p < b; p += 1)
    {
        fputc(t->bytes[p] == '\t' ? ' ' : t->bytes[p], out);
    }
    fputc('`', out);
}

// ---------------------------------------------------------------------------------------------------------------------
// The counts

typedef struct Stretch Stretch;
struct Stretch
{
    uint32_t bytes;
    uint32_t raw;
    uint32_t stream;
    uint8_t cls;
};

// The spine's work since the last stretch with tokens: directives, their lines, skipped bytes, files pushed.
typedef struct Spine Spine;
struct Spine
{
    uint64_t directives;
    uint64_t lines;
    uint64_t skipped;
    uint64_t pushes;
};
static Spine pending;

typedef struct Counts Counts;
struct Counts
{
    uint64_t units[4];                 // attempted, direct, refused, never asked
    uint64_t stream;
    uint64_t files[CLASSES];           // pushes
    uint64_t bytes[CLASSES];           // the files' bytes, each push counted
    uint64_t text_bytes[CLASSES];      // in stretches of text
    uint64_t directive_bytes[CLASSES]; // in active directives' lines
    uint64_t skipped_bytes[CLASSES];   // in skipped groups, with the directive that ends each
    uint64_t directives[CLASSES];      // active directive events
    uint64_t directive_lines[CLASSES];
    uint64_t skips[CLASSES];
    uint64_t stretches[CLASSES];
    uint64_t empty_stretches[CLASSES];
    uint64_t stretch_raw[CLASSES];
    uint64_t stretch_stream[CLASSES];
    uint64_t directive_stream[CLASSES]; // tokens the stream gained inside a directive's handling (none expected)
    uint64_t calls[CLASSES];
    uint64_t calls_by_mode[8];
    uint64_t names_without_paren[CLASSES];
    uint64_t names_before_directive[CLASSES];
    uint64_t hash_as_lparen[CLASSES];
    uint64_t hash_in_args[CLASSES];
    uint64_t hash_in_skipped_args[CLASSES];
    uint64_t calls_across_directive[CLASSES]; // by the text: a directive's '#' between a call's name and its ')'
    uint64_t call_end_differs;
    uint64_t builtins[8][3][CLASSES];  // __LINE__ .. __INCLUDE_LEVEL__ by context and class
    uint64_t counter_outside_directive;
    uint64_t counter_units;
    uint64_t line_units;
    uint64_t includes[CLASSES];
    uint64_t include_context[8];
    uint64_t reductions;
    uint64_t reductions_cross;
    uint64_t reductions_cross_taken;
    uint64_t bindings[CLASSES];
    uint64_t bindings_undef;
    uint64_t bindings_redefined;
    uint64_t names_bound_twice;
    uint64_t names_bound_twice_used;
    uint64_t lookups[CLASSES][4];
    uint64_t lookups_listed[CLASSES][4];
    uint64_t lookups_late[CLASSES][4];
    uint64_t directive_kinds[CLASSES][16]; // by FPP_KW_*, 0 a run of one-token #defines
    uint64_t pragmas[CLASSES];         // #pragma lines the direct path took (once, GCC system_header, ignored ones)
    uint64_t distinct_files[CLASSES];  // a unit's distinct files, summed over units
    uint64_t distinct_bytes[CLASSES];
    Stretch* list;
    uint64_t list_count;
    uint64_t list_cap;
};

static const char* const include_context_names[8] = {
    "between file-scope declarations",
    "inside a file-scope declaration",
    "inside a struct, union or enum body",
    "inside an initializer",
    "in a function body, between statements",
    "in a function body, inside a statement",
    "inside parentheses",
    "the stream's start",
};

static const char* const builtin_names[8] = { "__LINE__", "__FILE__", "__COUNTER__", "__DATE__", "__TIME__", "__BASE_FILE__", "__INCLUDE_LEVEL__", "?" };

static void add_stretch(Counts* c, uint8_t cls, uint64_t bytes, uint64_t raw, uint64_t stream)
{
    if (c->list_count == c->list_cap)
    {
        c->list_cap = c->list_cap == 0 ? 4096u : c->list_cap * 2u;
        c->list = realloc(c->list, (size_t)c->list_cap * sizeof(Stretch));
    }
    c->list[c->list_count] = (Stretch){ .bytes = (uint32_t)bytes, .raw = (uint32_t)raw, .stream = (uint32_t)stream, .cls = cls };
    c->list_count += 1u;
}

static void add_counts(Counts* to, const Counts* from)
{
    // Every field up to the list is a uint64_t.
    uint64_t* const a = (uint64_t*)to;
    const uint64_t* const b = (const uint64_t*)from;
    const size_t n = offsetof(Counts, list) / sizeof(uint64_t);
    for (size_t i = 0; i < n; i += 1)
    {
        a[i] += b[i];
    }
    for (uint64_t i = 0; i < from->list_count; i += 1)
    {
        const Stretch s = from->list[i];
        add_stretch(to, s.cls, s.bytes, s.raw, s.stream);
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// One unit's events

typedef struct FileState FileState;
struct FileState
{
    uint32_t serial;
    uint32_t parent;
    uint8_t cls;
    const Text* text;
    uint64_t at;        // the end of the last boundary: a directive's lines, a skipped group
    uint32_t out;       // the stream's count there, or at the last pop of a file it included
    uint64_t* directive_starts; // the '#' of each active directive and skipped group, in order
    uint32_t directive_count;
    uint32_t directive_cap;
};

typedef struct Include Include;
struct Include
{
    uint32_t out;
    uint32_t serial;
    uint64_t at;
};

typedef struct Unit Unit;
struct Unit
{
    const char* tag;
    const char* path;
    FileState* files;   // by serial
    uint32_t file_cap;
    uint32_t main_serial;
    Include* includes;
    uint32_t include_count;
    uint32_t include_cap;
};

static FileState* file_state(Unit* u, uint32_t serial)
{
    if (serial >= u->file_cap)
    {
        const uint32_t cap = serial * 2u + 16u;
        u->files = realloc(u->files, (size_t)cap * sizeof(FileState));
        memset(u->files + u->file_cap, 0, (size_t)(cap - u->file_cap) * sizeof(FileState));
        u->file_cap = cap;
    }
    return u->files + serial;
}

static void file_directive(FileState* f, uint64_t at)
{
    if (f->directive_count == f->directive_cap)
    {
        f->directive_cap = f->directive_cap == 0 ? 64u : f->directive_cap * 2u;
        f->directive_starts = realloc(f->directive_starts, (size_t)f->directive_cap * sizeof(uint64_t));
    }
    f->directive_starts[f->directive_count] = at;
    f->directive_count += 1u;
}

// A stretch of text: from where the file's last boundary ended to `end` (a directive's line start, or the file's end),
// with the stream's tokens the stretch gave.
static void close_stretch(Counts* c, FileState* f, uint64_t end, uint32_t out, FILE* stretches, const char* tag)
{
    if (f->text != NULL && f->text->bytes != NULL && f->cls < CLASSES)
    {
        const uint64_t a = f->at < f->text->size ? f->at : f->text->size;
        const uint64_t b = end < f->text->size ? end : f->text->size;
        const uint64_t bytes = b > a ? b - a : 0u;
        const uint64_t raw = b > a ? raw_tokens(f->text, a, b) : 0u;
        const uint64_t stream = out >= f->out ? out - f->out : 0u;
        if (raw == 0 && stream == 0)
        {
            c->empty_stretches[f->cls] += 1u;
        }
        else
        {
            c->stretches[f->cls] += 1u;
            c->stretch_raw[f->cls] += raw;
            c->stretch_stream[f->cls] += stream;
            add_stretch(c, f->cls, bytes, raw, stream);
            fprintf(stretches, "%s\t%s\t%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n", tag,
                    f->text->path, class_names[f->cls], a, bytes, raw, stream, pending.directives, pending.lines, pending.skipped, pending.pushes);
            memset(&pending, 0, sizeof(pending));
        }
        c->text_bytes[f->cls] += bytes;
    }
}

// The context of each #include in the stream, by one walk of its kinds.
static void include_contexts(Counts* c, Unit* u, const uint8_t* kinds, uint64_t count, FILE* cases)
{
    // Sorted by the stream's place (they come in order already).
    uint32_t next = 0;
    uint32_t braces[1024];
    uint32_t depth = 0;
    uint32_t parens = 0;
    uint32_t last = 0;
    uint32_t group_prev = 0;    // the kind before the outermost '(' of the last parenthesized group at file scope
    bool group_declarator = false;
    bool declaration_open = false;
    for (uint64_t i = 0; i <= count && next < u->include_count; i += 1)
    {
        while (next < u->include_count && u->includes[next].out == i)
        {
            uint32_t context = 7u;
            if (i > 0)
            {
                if (parens > 0)
                {
                    context = 6u;
                }
                else if (depth > 0)
                {
                    const uint32_t outer = braces[0];
                    if (outer == 'B')
                    {
                        context = last == TOK_SEMI || last == TOK_LBRACE || last == TOK_RBRACE ? 4u : 5u;
                    }
                    else
                    {
                        context = outer == 'I' ? 3u : 2u;
                    }
                }
                else
                {
                    context = declaration_open ? 1u : 0u;
                }
            }
            c->include_context[context] += 1u;
            if (context != 0u && context != 7u)
            {
                const FileState* const f = file_state(u, u->includes[next].serial);
                fprintf(cases, "%s\t%s\tinclude %s\t%s:%" PRIu64 "\t", u->tag, u->path, include_context_names[context], f->text != NULL ? f->text->path : "?",
                        f->text != NULL && f->text->bytes != NULL ? line_of(f->text, u->includes[next].at) : 0u);
                if (f->text != NULL)
                {
                    snippet(cases, f->text, u->includes[next].at);
                }
                fputc('\n', cases);
            }
            next += 1u;
        }
        if (i == count)
        {
            break;
        }
        const uint32_t k = kinds[i];
        if (k == TOK_LPAREN)
        {
            if (parens == 0 && depth == 0)
            {
                group_prev = last;
            }
            parens += 1u;
        }
        else if (k == TOK_RPAREN)
        {
            parens -= parens > 0 ? 1u : 0u;
            if (parens == 0 && depth == 0)
            {
                group_declarator = group_prev == TOK_IDENT || group_prev == TOK_RPAREN;
            }
        }
        else if (k == TOK_LBRACE && parens == 0)
        {
            uint32_t type = 'S';
            if (depth > 0)
            {
                type = braces[depth - 1u] == 'B' ? 'B' : braces[depth - 1u];
            }
            else if (last == TOK_RPAREN && group_declarator)
            {
                type = 'B';
            }
            else if (last == TOK_ASSIGN)
            {
                type = 'I';
            }
            if (depth < 1024u)
            {
                braces[depth] = type;
            }
            depth += 1u;
        }
        else if (k == TOK_RBRACE && parens == 0 && depth > 0)
        {
            depth -= 1u;
            if (depth == 0)
            {
                declaration_open = braces[0] != 'B';
            }
        }
        else if (k == TOK_SEMI && parens == 0 && depth == 0)
        {
            declaration_open = false;
        }
        else if (depth == 0 && parens == 0)
        {
            declaration_open = true;
        }
        if (k == TOK_LPAREN && depth == 0 && parens == 1)
        {
            // keep the declaration open
            declaration_open = true;
        }
        last = k;
    }
}

static int compare_u32(const void* a, const void* b)
{
    const uint32_t x = *(const uint32_t*)a;
    const uint32_t y = *(const uint32_t*)b;
    return (x > y) - (x < y);
}

// One unit: its events read, its counts added to `c`; its line in units.tsv. Returns false where it has no events.
static bool unit_read(Counts* c, const char* tag, const char* path, const char* events_path, FILE* units, FILE* stretches, FILE* all_cases, char* out_reason)
{
    snprintf(out_reason, 256, "not asked");
    // A unit's cases wait for its outcome, which each of their lines starts with.
    char* case_text = NULL;
    size_t case_size = 0;
    FILE* const cases = open_memstream(&case_text, &case_size);
    FILE* const in = fopen(events_path, "r");
    if (in == NULL)
    {
        c->units[3] += 1u;
        fprintf(units, "%s\t%s\tnot-asked\t-\n", tag, path);
        fclose(cases);
        free(case_text);
        return false;
    }
    Counts mine;
    memset(&mine, 0, sizeof(mine));
    Unit u = { .tag = tag, .path = path };
    char* line = NULL;
    size_t line_cap = 0;
    int status = -2;
    char reason[256] = "-";
    char last_pragma[64] = "-";
    uint32_t last_builtin = 0;
    memset(&pending, 0, sizeof(pending));
    uint32_t stream = 0;
    uint64_t counter_here = 0;
    uint64_t line_here = 0;
    while (getline(&line, &line_cap, in) > 0)
    {
        line[strcspn(line, "\n")] = '\0';
        const char kind = line[0];
        const char* const rest = line + (line[1] == ' ' ? 2 : 3);
        if (kind == 'M' && line[1] == ' ')
        {
            u.main_serial = (uint32_t)strtoul(rest, NULL, 10);
            FileState* const f = file_state(&u, u.main_serial);
            if (f->cls == 1u)
            {
                mine.files[1] -= 1u;
                mine.bytes[1] -= f->text != NULL ? f->text->size : 0u;
                mine.distinct_files[1] -= 1u;
                mine.distinct_bytes[1] -= f->text != NULL ? f->text->size : 0u;
                f->cls = 0u;
                mine.files[0] += 1u;
                mine.bytes[0] += f->text != NULL ? f->text->size : 0u;
                mine.distinct_files[0] += 1u;
                mine.distinct_bytes[0] += f->text != NULL ? f->text->size : 0u;
            }
        }
        else if (kind == 'F')
        {
            uint32_t serial, parent, depth, cls, system, out;
            unsigned long long size;
            int used = 0;
            if (sscanf(rest, "%u %u %u %u %u %llu %u %n", &serial, &parent, &depth, &cls, &system, &size, &out, &used) >= 7)
            {
                FileState* const f = file_state(&u, serial);
                f->serial = serial;
                f->parent = parent;
                f->cls = (uint8_t)(cls < CLASSES ? cls : 1u);
                f->text = text_of(rest + used);
                f->at = 0;
                f->out = out;
                mine.files[f->cls] += 1u;
                mine.bytes[f->cls] += size;
                pending.pushes += 1u;
                bool seen = false;
                for (uint32_t s = 1; s < u.file_cap && !seen; s += 1)
                {
                    seen = s != serial && u.files[s].text == f->text;
                }
                if (!seen)
                {
                    mine.distinct_files[f->cls] += 1u;
                    mine.distinct_bytes[f->cls] += size;
                }
                (void)depth;
                (void)system;
            }
        }
        else if (kind == 'X')
        {
            uint32_t serial, out;
            unsigned long long at;
            if (sscanf(rest, "%u %u %llu", &serial, &out, &at) == 3)
            {
                FileState* const f = file_state(&u, serial);
                close_stretch(&mine, f, f->text != NULL ? f->text->size : at, out, stretches, tag);
                f->at = f->text != NULL ? f->text->size : at;
                if (f->parent != 0)
                {
                    file_state(&u, f->parent)->out = out;
                }
            }
        }
        else if (kind == 'D')
        {
            uint32_t serial, pkw, out0, out1, v0, v1;
            unsigned long long start, end;
            if (sscanf(rest, "%u %llu %llu %u %u %u %u %u", &serial, &start, &end, &pkw, &out0, &out1, &v0, &v1) == 8)
            {
                FileState* const f = file_state(&u, serial);
                const uint64_t from = f->text != NULL && f->text->bytes != NULL ? line_start(f->text, start) : start;
                close_stretch(&mine, f, from, out0, stretches, tag);
                const uint64_t to = f->text != NULL && f->text->bytes != NULL ? past_newline(f->text, end) : end;
                if (f->cls < CLASSES)
                {
                    mine.directives[f->cls] += 1u;
                    mine.directive_bytes[f->cls] += to > from ? to - from : 0u;
                    mine.directive_lines[f->cls] += f->text != NULL && f->text->bytes != NULL ? newlines(f->text, from, to) : 0u;
                    pending.directives += 1u;
                    mine.directive_kinds[f->cls][pkw < 16u ? pkw : 0u] += 1u;
                    pending.lines += f->text != NULL && f->text->bytes != NULL ? newlines(f->text, from, to) : 0u;
                    mine.directive_stream[f->cls] += out1 - out0;
                    if (pkw == KW_INCLUDE || pkw == KW_INCLUDE_NEXT)
                    {
                        mine.includes[f->cls] += 1u;
                        if (u.include_count == u.include_cap)
                        {
                            u.include_cap = u.include_cap == 0 ? 64u : u.include_cap * 2u;
                            u.includes = realloc(u.includes, (size_t)u.include_cap * sizeof(Include));
                        }
                        u.includes[u.include_count] = (Include){ .out = out0, .serial = serial, .at = start };
                        u.include_count += 1u;
                    }
                }
                file_directive(f, start);
                f->at = to;
                f->out = out1;
            }
        }
        else if (kind == 'K')
        {
            uint32_t serial, pkw, out;
            unsigned long long start, end;
            if (sscanf(rest, "%u %llu %llu %u %u", &serial, &start, &end, &pkw, &out) == 5)
            {
                FileState* const f = file_state(&u, serial);
                close_stretch(&mine, f, start, out, stretches, tag);
                const uint64_t to = f->text != NULL && f->text->bytes != NULL ? past_newline(f->text, end) : end;
                if (f->cls < CLASSES)
                {
                    mine.skips[f->cls] += 1u;
                    mine.skipped_bytes[f->cls] += to > start ? to - start : 0u;
                    pending.skipped += to > start ? to - start : 0u;
                }
                file_directive(f, start);
                f->at = to;
                f->out = out;
            }
        }
        else if (kind == 'B')
        {
            uint32_t version, id, bkind, redefined, cls;
            if (sscanf(rest, "%u %u %u %u %u", &version, &id, &bkind, &redefined, &cls) == 5)
            {
                mine.bindings[cls < CLASSES ? cls : 1u] += 1u;
                mine.bindings_undef += bkind == 2u ? 1u : 0u;
                mine.bindings_redefined += bkind == 1u && redefined != 0 ? 1u : 0u;
            }
        }
        else if ((kind == 'C' || kind == 'N') && line[1] == ' ')
        {
            uint32_t serial, name, end = 0, mode = 0, out;
            const bool call = kind == 'C';
            const int got = call ? sscanf(rest, "%u %u %u %u %u", &serial, &name, &end, &mode, &out) : sscanf(rest, "%u %u %u", &serial, &name, &out);
            if (got == (call ? 5 : 3))
            {
                FileState* const f = file_state(&u, serial);
                const uint8_t cls = f->cls < CLASSES ? f->cls : 1u;
                if (call)
                {
                    mine.calls[cls] += 1u;
                    mine.calls_by_mode[mode < 8u ? mode : 7u] += 1u;
                    // The call's ')' by the text, and whether a line that starts with '#' (a directive the front read
                    // as a directive, or one it read inside the arguments) lies between its name and that ')'.
                    if (f->text != NULL && f->text->bytes != NULL)
                    {
                        const uint64_t mine_end = call_end(f->text, name, f->text->size);
                        if (end != 0 && mine_end != 0 && mine_end != end)
                        {
                            mine.call_end_differs += 1u;
                            fprintf(cases, "%s\t%s\tcall-end-differs front %u text %" PRIu64 "\t%s:%" PRIu64 "\t", tag, path, end, mine_end, f->text->path, line_of(f->text, name));
                            snippet(cases, f->text, name);
                            fputc('\n', cases);
                        }
                        const uint64_t stop = end != 0 ? end : mine_end;
                        bool line_begin = false;
                        bool crossing = false;
                        for (uint64_t p = name; p < stop && !crossing; p += 1)
                        {
                            const uint8_t b = f->text->bytes[p];
                            if (b == '\n')
                            {
                                line_begin = true;
                            }
                            else if (b == '#' && line_begin)
                            {
                                crossing = true;
                            }
                            else if (!is_space(b))
                            {
                                line_begin = false;
                            }
                        }
                        if (crossing)
                        {
                            mine.calls_across_directive[cls] += 1u;
                            fprintf(cases, "%s\t%s\tcall-across-directive mode %u\t%s:%" PRIu64 "\t", tag, path, mode, f->text->path, line_of(f->text, name));
                            snippet(cases, f->text, name);
                            fputc('\n', cases);
                        }
                    }
                }
                else
                {
                    mine.names_without_paren[cls] += 1u;
                    if (f->text != NULL && f->text->bytes != NULL)
                    {
                        uint64_t p = name;
                        while (p < f->text->size && is_ident(f->text->bytes[p]))
                        {
                            p += 1u;
                        }
                        bool crossed = false;
                        p = skip_blank(f->text, p, f->text->size, &crossed);
                        if (crossed && p < f->text->size && f->text->bytes[p] == '#')
                        {
                            mine.names_before_directive[cls] += 1u;
                            fprintf(cases, "%s\t%s\tname-before-directive\t%s:%" PRIu64 "\t", tag, path, f->text->path, line_of(f->text, name));
                            snippet(cases, f->text, name);
                            fputc('\n', cases);
                        }
                    }
                }
            }
        }
        else if (kind == 'H')
        {
            uint32_t serial, context;
            unsigned long long at;
            if (sscanf(rest, "%u %llu %u", &serial, &at, &context) == 3)
            {
                FileState* const f = file_state(&u, serial);
                const uint8_t cls = f->cls < CLASSES ? f->cls : 1u;
                static const char* const names[4] = { "?", "hash-as-lparen", "hash-in-arguments", "hash-in-skipped-arguments" };
                if (context == 1u)
                {
                    mine.hash_as_lparen[cls] += 1u;
                }
                else if (context == 2u)
                {
                    mine.hash_in_args[cls] += 1u;
                }
                else
                {
                    mine.hash_in_skipped_args[cls] += 1u;
                }
                fprintf(cases, "%s\t%s\t%s\t%s:%" PRIu64 "\t", tag, path, names[context < 4u ? context : 0u], f->text != NULL ? f->text->path : "?",
                        f->text != NULL && f->text->bytes != NULL ? line_of(f->text, at) : 0u);
                if (f->text != NULL)
                {
                    snippet(cases, f->text, at);
                }
                fputc('\n', cases);
            }
        }
        else if (kind == 'L' && line[1] == ' ')
        {
            uint32_t bkind, context, cls, value;
            if (sscanf(rest, "%u %u %u %u", &bkind, &context, &cls, &value) == 4)
            {
                const uint32_t b = bkind >= KW_LINE_MACRO && bkind <= KW_INCLUDE_LEVEL_MACRO ? bkind - KW_LINE_MACRO : 7u;
                mine.builtins[b][context < 3u ? context : 2u][cls < CLASSES ? cls : 1u] += 1u;
                if (bkind == KW_COUNTER_MACRO && context != 1u)
                {
                    mine.counter_outside_directive += 1u;
                    counter_here += 1u;
                    fprintf(cases, "%s\t%s\tcounter context %u class %s\t-\n", tag, path, context, class_names[cls < CLASSES ? cls : 1u]);
                }
                line_here += bkind == KW_LINE_MACRO && context != 1u ? 1u : 0u;
            }
        }
        else if (kind == 'R')
        {
            uint32_t serial, at, prev, same;
            if (sscanf(rest, "%u %u %u %u", &serial, &at, &prev, &same) == 4)
            {
                mine.reductions += 1u;
                if (same == 0)
                {
                    mine.reductions_cross += 1u;
                    const bool statement = prev == TOK_LBRACE || prev == TOK_RBRACE || prev == TOK_SEMI || prev == 73u || prev == 71u;
                    mine.reductions_cross_taken += statement ? 1u : 0u;
                    FileState* const f = file_state(&u, serial);
                    fprintf(cases, "%s\t%s\treduction-reads-last-stretch prev %u\t%s:%" PRIu64 "\t", tag, path, prev, f->text != NULL ? f->text->path : "?",
                            f->text != NULL && f->text->bytes != NULL ? line_of(f->text, at) : 0u);
                    if (f->text != NULL)
                    {
                        snippet(cases, f->text, at);
                    }
                    fputc('\n', cases);
                }
            }
        }
        else if (kind == 'P')
        {
            uint32_t cls;
            int used = 0;
            if (sscanf(rest, "%u %n", &cls, &used) >= 1)
            {
                mine.pragmas[cls < CLASSES ? cls : 1u] += 1u;
                snprintf(last_pragma, sizeof(last_pragma), "%s", rest + used);
            }
        }
        else if (kind == 'Q')
        {
            uint32_t qkind, cls;
            if (sscanf(rest, "%u %u", &qkind, &cls) == 2)
            {
                last_builtin = qkind;
            }
        }
        else if (kind == 'S')
        {
            int used = 0;
            if (sscanf(rest, "%d %u %n", &status, &stream, &used) >= 2)
            {
                snprintf(reason, sizeof(reason), "%s", rest + used);
            }
        }
        else if (kind == 'L' && line[1] == 'K')
        {
            uint32_t cls, context;
            unsigned long long total, listed, late;
            if (sscanf(rest, "%u %u %llu %llu %llu", &cls, &context, &total, &listed, &late) == 5 && cls < CLASSES && context < 4u)
            {
                mine.lookups[cls][context] += total;
                mine.lookups_listed[cls][context] += listed;
                mine.lookups_late[cls][context] += late;
            }
        }
        else if (kind == 'N' && line[1] == 'B')
        {
            uint32_t id, bound;
            unsigned long long text, text_late, rescan, rescan_late;
            int used = 0;
            if (sscanf(rest, "%u %u %llu %llu %llu %llu %n", &id, &bound, &text, &text_late, &rescan, &rescan_late, &used) >= 6)
            {
                mine.names_bound_twice += 1u;
                mine.names_bound_twice_used += text + rescan != 0 ? 1u : 0u;
                if (text + rescan != 0)
                {
                    fprintf(cases, "%s\t%s\tname-bound-%u-times text %llu (after its second binding %llu) rescans %llu (%llu)\t%s\n", tag, path, bound, text,
                            text_late, rescan, rescan_late, rest + used);
                }
            }
        }
    }
    free(line);
    fclose(in);

    const char* verdict = "refused";
    if (status != 0 && strcmp(reason, "semantic pragma") == 0)
    {
        snprintf(reason, sizeof(reason), "semantic pragma: #pragma %s", last_pragma);
    }
    else if (status != 0 && strcmp(reason, "builtin macro the direct path doesn't expand") == 0)
    {
        snprintf(reason, sizeof(reason), "builtin macro the direct path doesn't expand: %s",
                 last_builtin == 26u ? "_Pragma" : (last_builtin == 27u ? "__TIMESTAMP__" : (last_builtin == 28u ? "__FILE_NAME__" : "a __has_ query outside #if")));
    }
    snprintf(out_reason, 256, "%s", status == 0 ? "direct" : reason);
    if (status == 0)
    {
        verdict = "direct";
        mine.units[1] = 1u;
        mine.stream = stream;
        mine.counter_units = counter_here != 0 ? 1u : 0u;
        mine.line_units = line_here != 0 ? 1u : 0u;
        // The includes' contexts, from the stream's kinds.
        char kinds_path[4096];
        snprintf(kinds_path, sizeof(kinds_path), "%s.kinds", events_path);
        const Text* const kinds = text_of(kinds_path);
        if (kinds->bytes != NULL || stream == 0)
        {
            include_contexts(&mine, &u, kinds->bytes, kinds->size, cases);
        }
    }
    else
    {
        mine.units[2] = 1u;
    }
    mine.units[0] = 1u;
    if (status == 0)
    {
        add_counts(c, &mine);
    }
    else
    {
        // A refused unit adds its count and nothing else: its events stop at the refusal.
        c->units[0] += 1u;
        c->units[2] += 1u;
    }
    fprintf(units, "%s\t%s\t%s\t%s\t%u\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64
                   "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n",
            tag, path, verdict, reason, stream, mine.bytes[0], mine.bytes[1], mine.directives[0], mine.directives[1], mine.stretches[0], mine.stretches[1],
            mine.hash_in_args[0] + mine.hash_in_args[1], mine.hash_in_skipped_args[0] + mine.hash_in_skipped_args[1],
            mine.calls_across_directive[0] + mine.calls_across_directive[1], mine.counter_outside_directive, mine.names_bound_twice,
            mine.lookups_listed[0][0] + mine.lookups_listed[1][0]);
    fclose(cases);
    for (char* l = case_text; l != NULL && *l != '\0';)
    {
        char* const e = strchr(l, '\n');
        fprintf(all_cases, "%s\t%.*s\n", verdict, (int)(e != NULL ? e - l : (ptrdiff_t)strlen(l)), l);
        l = e != NULL ? e + 1 : NULL;
    }
    free(case_text);
    for (uint32_t i = 0; i < u.file_cap; i += 1)
    {
        free(u.files[i].directive_starts);
    }
    free(u.files);
    free(u.includes);
    free(mine.list);
    return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// The report

static uint32_t percentile(const uint32_t* sorted, uint64_t n, double q)
{
    return n == 0 ? 0u : sorted[(uint64_t)(q * (double)(n - 1u) + 0.5)];
}

static void distribution(FILE* out, const char* name, const Counts* c, int cls, int field)
{
    uint64_t n = 0;
    uint32_t* const v = malloc((size_t)(c->list_count + 1u) * sizeof(uint32_t));
    uint64_t sum = 0;
    for (uint64_t i = 0; i < c->list_count; i += 1)
    {
        const Stretch s = c->list[i];
        if (cls < 0 || s.cls == (uint8_t)cls)
        {
            const uint32_t x = field == 0 ? s.bytes : (field == 1 ? s.raw : s.stream);
            v[n] = x;
            n += 1u;
            sum += x;
        }
    }
    qsort(v, n, sizeof(uint32_t), compare_u32);
    fprintf(out, "  %-28s n %7" PRIu64 "  mean %8.1f  p10 %6u  p25 %6u  p50 %6u  p75 %6u  p90 %7u  p99 %8u  max %8u\n", name, n,
            n != 0 ? (double)sum / (double)n : 0.0, percentile(v, n, 0.10), percentile(v, n, 0.25), percentile(v, n, 0.50), percentile(v, n, 0.75),
            percentile(v, n, 0.90), percentile(v, n, 0.99), n != 0 ? v[n - 1u] : 0u);
    // Where the work is: the share of the field's total in stretches of at least 2^k.
    fprintf(out, "  %-28s share of the total in stretches of at least:", "");
    for (uint32_t k = 4; k <= 20; k += 2)
    {
        uint64_t above = 0;
        for (uint64_t i = 0; i < n; i += 1)
        {
            above += v[i] >= (UINT32_C(1) << k) ? v[i] : 0u;
        }
        fprintf(out, " %u:%.0f%%", 1u << k, sum != 0 ? 100.0 * (double)above / (double)sum : 0.0);
    }
    fputc('\n', out);
    free(v);
}

// Tasks of at least `target` bytes of text, each a run of consecutive stretches (in the order the front met them).
static void tasks(FILE* out, const Counts* c, int cls, uint32_t target)
{
    uint64_t count = 0;
    uint64_t largest = 0;
    uint64_t total = 0;
    uint64_t current = 0;
    uint64_t current_stretches = 0;
    uint64_t stretches_most = 0;
    for (uint64_t i = 0; i < c->list_count; i += 1)
    {
        const Stretch s = c->list[i];
        if (cls < 0 || s.cls == (uint8_t)cls)
        {
            current += s.bytes;
            current_stretches += 1u;
            total += s.bytes;
            if (current >= target)
            {
                count += 1u;
                largest = current > largest ? current : largest;
                stretches_most = current_stretches > stretches_most ? current_stretches : stretches_most;
                current = 0;
                current_stretches = 0;
            }
        }
    }
    if (current != 0)
    {
        count += 1u;
        largest = current > largest ? current : largest;
    }
    fprintf(out, "    tasks of %7u bytes or more: %7" PRIu64 ", the largest %8" PRIu64 " bytes (%.1f%% of %" PRIu64 "), at most %" PRIu64 " stretches a task\n", target,
            count, largest, total != 0 ? 100.0 * (double)largest / (double)total : 0.0, total, stretches_most);
}

static void report(FILE* out, const char* tag, const Counts* c)
{
    fprintf(out, "== %s\n", tag);
    fprintf(out, "units: %" PRIu64 " asked, %" PRIu64 " direct, %" PRIu64 " refused; %" PRIu64 " never asked (their options keep them off the direct path)\n", c->units[0],
            c->units[1], c->units[2], c->units[3]);
    if (c->units[1] == 0)
    {
        fputc('\n', out);
        return;
    }
    fprintf(out, "the direct units' stream: %" PRIu64 " tokens\n", c->stream);
    for (uint32_t k = 0; k < 2; k += 1)
    {
        fprintf(out, "%s: %" PRIu64 " pushes, %" PRIu64 " bytes: text %" PRIu64 " (%.1f%%), directive lines %" PRIu64 " (%.1f%%), skipped groups %" PRIu64 " (%.1f%%)\n",
                class_names[k], c->files[k], c->bytes[k], c->text_bytes[k], c->bytes[k] != 0 ? 100.0 * (double)c->text_bytes[k] / (double)c->bytes[k] : 0.0,
                c->directive_bytes[k], c->bytes[k] != 0 ? 100.0 * (double)c->directive_bytes[k] / (double)c->bytes[k] : 0.0, c->skipped_bytes[k],
                c->bytes[k] != 0 ? 100.0 * (double)c->skipped_bytes[k] / (double)c->bytes[k] : 0.0);
        fprintf(out, "  %" PRIu64 " active directives (%" PRIu64 " lines), %" PRIu64 " skipped groups; %" PRIu64 " stretches of text with tokens (%" PRIu64 " raw tokens, %" PRIu64
                     " stream tokens), %" PRIu64 " without; %" PRIu64 " includes; %" PRIu64 " bindings\n",
                c->directives[k], c->directive_lines[k], c->skips[k], c->stretches[k], c->stretch_raw[k], c->stretch_stream[k], c->empty_stretches[k], c->includes[k],
                c->bindings[k]);
        fprintf(out, "  stream tokens made inside a directive's handling: %" PRIu64 "\n", c->directive_stream[k]);
    }
    fprintf(out, "predefines and -D: %" PRIu64 " pushes, %" PRIu64 " bindings\n", c->files[2], c->bindings[2]);
    static const char* const kind_names[16] = { "one-token #define runs", "#if", "#ifdef", "#ifndef", "#elif", "#else", "#endif", "#define", "#undef",
                                                "#include", "#include_next", "#line", "#pragma", "#error", "#warning", "#embed" };
    for (uint32_t k = 0; k < 2; k += 1)
    {
        fprintf(out, "%s' active directives by kind:", class_names[k]);
        for (uint32_t d = 0; d < 16; d += 1)
        {
            if (c->directive_kinds[k][d] != 0)
            {
                fprintf(out, " %s %" PRIu64 ";", kind_names[d], c->directive_kinds[k][d]);
            }
        }
        fputc('\n', out);
    }
    fprintf(out, "headers: %" PRIu64 " distinct files a unit, summed (%" PRIu64 " bytes); #pragma lines taken: main %" PRIu64 ", headers %" PRIu64 "\n", c->distinct_files[1],
            c->distinct_bytes[1], c->pragmas[0], c->pragmas[1]);

    fprintf(out, "\n1. calls of function-like macros named in the text (main, headers): %" PRIu64 ", %" PRIu64 "; by the front's mode: general %" PRIu64 ", no parameter used %" PRIu64
                 " (+%" PRIu64 " as a cast), identity %" PRIu64 "\n",
            c->calls[0], c->calls[1], c->calls_by_mode[0], c->calls_by_mode[2], c->calls_by_mode[3], c->calls_by_mode[5]);
    fprintf(out, "   whose arguments cross a directive line, by the text: %" PRIu64 ", %" PRIu64 "\n", c->calls_across_directive[0], c->calls_across_directive[1]);
    fprintf(out, "   a line-start '#' read as a call's argument: %" PRIu64 ", %" PRIu64 "; inside arguments skipped unread: %" PRIu64 ", %" PRIu64 "\n", c->hash_in_args[0],
            c->hash_in_args[1], c->hash_in_skipped_args[0], c->hash_in_skipped_args[1]);
    fprintf(out, "   a function-like macro's name without '(': %" PRIu64 ", %" PRIu64 "; of them the last token before a directive line: %" PRIu64 ", %" PRIu64
                 "; a line-start '#' met looking for the '(': %" PRIu64 ", %" PRIu64 "\n",
            c->names_without_paren[0], c->names_without_paren[1], c->names_before_directive[0], c->names_before_directive[1], c->hash_as_lparen[0], c->hash_as_lparen[1]);
    fprintf(out, "   a call whose ')' the front and the text place differently: %" PRIu64 "\n", c->call_end_differs);

    fprintf(out, "\n2, 5. builtin macros expanded (text level / directive / expansion or argument), main and headers:\n");
    for (uint32_t b = 0; b < 7; b += 1)
    {
        uint64_t any = 0;
        for (uint32_t x = 0; x < 3; x += 1)
        {
            any += c->builtins[b][x][0] + c->builtins[b][x][1];
        }
        if (any != 0)
        {
            fprintf(out, "   %-18s main %" PRIu64 " / %" PRIu64 " / %" PRIu64 "; headers %" PRIu64 " / %" PRIu64 " / %" PRIu64 "\n", builtin_names[b], c->builtins[b][0][0],
                    c->builtins[b][1][0], c->builtins[b][2][0], c->builtins[b][0][1], c->builtins[b][1][1], c->builtins[b][2][1]);
        }
    }
    fprintf(out, "   __COUNTER__ outside a directive: %" PRIu64 " (in %" PRIu64 " units); units that expand __LINE__ outside a directive: %" PRIu64 "\n",
            c->counter_outside_directive, c->counter_units, c->line_units);

    fprintf(out, "\n4. includes by where the stream stands at them:");
    for (uint32_t k = 0; k < 8; k += 1)
    {
        if (c->include_context[k] != 0)
        {
            fprintf(out, " %s %" PRIu64 ";", include_context_names[k], c->include_context[k]);
        }
    }
    fputc('\n', out);

    fprintf(out, "\n6. bindings: %" PRIu64 " (#undef of a defined name %" PRIu64 ", a #define of a defined name %" PRIu64 "); names bound more than once %" PRIu64
                 " (%" PRIu64 " of them asked about after the predefines)\n",
            c->bindings[0] + c->bindings[1] + c->bindings[2], c->bindings_undef, c->bindings_redefined, c->names_bound_twice, c->names_bound_twice_used);
    static const char* const context_names[4] = { "text", "directives", "?", "rescans" };
    for (uint32_t k = 0; k < 2; k += 1)
    {
        for (uint32_t x = 0; x < 4; x += 1)
        {
            if (c->lookups[k][x] != 0)
            {
                fprintf(out, "   lookups, %s %s: %" PRIu64 ", of them a name bound more than once %" PRIu64 ", after its second binding %" PRIu64 "\n", class_names[k],
                        context_names[x], c->lookups[k][x], c->lookups_listed[k][x], c->lookups_late[k][x]);
            }
        }
    }

    fprintf(out, "\n+. the front's reduction of `assert(x);` read the stream's last token: %" PRIu64 " times, %" PRIu64
                 " of them a token of an earlier stretch (%" PRIu64 " of those a statement's end)\n",
            c->reductions, c->reductions_cross, c->reductions_cross_taken);

    fprintf(out, "\n7. the stretches of text between directive lines:\n");
    for (int k = 0; k < 2; k += 1)
    {
        char name[64];
        snprintf(name, sizeof(name), "%s, bytes", class_names[k]);
        distribution(out, name, c, k, 0);
        snprintf(name, sizeof(name), "%s, raw tokens", class_names[k]);
        distribution(out, name, c, k, 1);
        snprintf(name, sizeof(name), "%s, stream tokens", class_names[k]);
        distribution(out, name, c, k, 2);
    }
    for (int k = 0; k < 2; k += 1)
    {
        fprintf(out, "  %s, consecutive stretches taken as one task:\n", class_names[k]);
        static const uint32_t targets[] = { 1024u, 4096u, 16384u, 32768u, 65536u, 262144u };
        for (uint32_t i = 0; i < sizeof(targets) / sizeof(targets[0]); i += 1)
        {
            tasks(out, c, k, targets[i]);
        }
    }
    fputc('\n', out);
}

typedef struct Tag Tag;
struct Tag
{
    char* name;
    Counts counts;
    char reasons[64][256];
    uint64_t reason_counts[64];
    uint32_t reason_count;
};

int main(int argc, char** argv)
{
    if (argc != 3)
    {
        fprintf(stderr, "usage: census MANIFEST OUT_DIRECTORY\n");
        return 2;
    }
    FILE* const manifest = fopen(argv[1], "r");
    if (manifest == NULL)
    {
        perror(argv[1]);
        return 1;
    }
    char path[4096];
    snprintf(path, sizeof(path), "%s/units.tsv", argv[2]);
    FILE* const units = fopen(path, "w");
    snprintf(path, sizeof(path), "%s/stretches.tsv", argv[2]);
    FILE* const stretches = fopen(path, "w");
    snprintf(path, sizeof(path), "%s/cases.txt", argv[2]);
    FILE* const cases = fopen(path, "w");
    snprintf(path, sizeof(path), "%s/summary.txt", argv[2]);
    FILE* const summary = fopen(path, "w");
    if (units == NULL || stretches == NULL || cases == NULL || summary == NULL)
    {
        perror(argv[2]);
        return 1;
    }
    fprintf(units, "tag\tunit\tpath\treason\tstream\tmain-bytes\theader-bytes\tmain-directives\theader-directives\tmain-stretches\theader-stretches\thash-in-args\thash-in-skipped-args\tcalls-across\tcounter\tnames-bound-twice\ttext-lookups-listed\n");
    fprintf(stretches, "tag\tfile\tclass\tstart\tbytes\traw\tstream\tdirectives-before\tlines-before\tskipped-before\tpushes-before\n");
    Tag tags[64];
    uint32_t tag_count = 0;
    char* line = NULL;
    size_t cap = 0;
    while (getline(&line, &cap, manifest) > 0)
    {
        line[strcspn(line, "\n")] = '\0';
        char* const tab1 = strchr(line, '\t');
        char* const tab2 = tab1 != NULL ? strchr(tab1 + 1, '\t') : NULL;
        if (tab2 == NULL)
        {
            continue;
        }
        *tab1 = '\0';
        *tab2 = '\0';
        uint32_t t = 0;
        while (t < tag_count && strcmp(tags[t].name, line) != 0)
        {
            t += 1u;
        }
        if (t == tag_count && tag_count < 64u)
        {
            tags[t].name = strdup(line);
            memset(&tags[t].counts, 0, sizeof(Counts));
            tags[t].reason_count = 0;
            tag_count += 1u;
        }
        if (t < tag_count)
        {
            char why[256];
            unit_read(&tags[t].counts, line, tab1 + 1, tab2 + 1, units, stretches, cases, why);
            Tag* const g = tags + t;
            uint32_t r = 0;
            while (r < g->reason_count && strcmp(g->reasons[r], why) != 0)
            {
                r += 1u;
            }
            if (r == g->reason_count && r < 64u)
            {
                snprintf(g->reasons[r], 256, "%s", why);
                g->reason_counts[r] = 0;
                g->reason_count += 1u;
            }
            if (r < g->reason_count)
            {
                g->reason_counts[r] += 1u;
            }
        }
    }
    Counts all;
    memset(&all, 0, sizeof(all));
    for (uint32_t t = 0; t < tag_count; t += 1)
    {
        report(summary, tags[t].name, &tags[t].counts);
        fprintf(summary, "  the units by outcome:");
        for (uint32_t r = 0; r < tags[t].reason_count; r += 1)
        {
            fprintf(summary, " %s %" PRIu64 ";", tags[t].reasons[r], tags[t].reason_counts[r]);
        }
        fprintf(summary, "\n\n");
        add_counts(&all, &tags[t].counts);
    }
    report(summary, "all", &all);
    fclose(summary);
    fclose(cases);
    fclose(stretches);
    fclose(units);
    free(line);
    return 0;
}
