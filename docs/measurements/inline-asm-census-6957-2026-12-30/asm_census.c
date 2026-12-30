// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Counts what the `asm` statements of preprocessed C files use (buster#6957): their instructions, prefixes, directives, constraint
// letters, operand modifiers, clobbers and forms.
//
//   asm_census GROUP < LIST > OUT.tsv      LIST has the paths of preprocessed files, one a line
//
// A line of OUT is GROUP, kind, what, how many statements have it, how many different statements, and one of those files. A statement counts
// once for each thing it has. Two statements are the same if their text, constraints and clobbers are, whatever the operands' expressions.
// Functions that a file only declares or never calls count too: the census reads text, and doesn't compile.
//
// `asm` that names a symbol, as in `int f(void) __asm__("g");`, isn't a statement. It counts as such, by the byte in front of it. A piece of
// text inside `{att|intel}` counts as its first alternative. Text between .pushsection and .popsection counts under "section".
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    CENSUS_TEXT = 1 << 20,
    CENSUS_PARTS = 256,
    CENSUS_SLOTS = 1 << 20,
};

typedef struct Entry Entry;
struct Entry
{
    char* key; // kind, tab, what
    uint64_t count;
    uint64_t distinct;
    uint64_t last; // the statement that was counted last, so that each counts once
    char* file;
};

static Entry entries[CENSUS_SLOTS];
static uint64_t seen[CENSUS_SLOTS]; // hashes of statements
static uint64_t statement;          // the number of the one being read
static bool is_new;
static const char* file_name;

static void die(const char* what)
{
    fprintf(stderr, "asm_census: %s\n", what);
    exit(1);
}

static uint64_t hash_bytes(const char* p, size_t n, uint64_t h)
{
    for (size_t i = 0; i < n; i += 1)
    {
        h = (h ^ (unsigned char)p[i]) * UINT64_C(0x100000001b3);
    }
    return h;
}

static void note(const char* kind, const char* what, size_t n)
{
    char key[512];
    const int k = snprintf(key, sizeof(key), "%s\t%.*s", kind, (int)(n < 400 ? n : 400), what);
    for (int i = 0; i < k; i += 1)
    {
        key[i] = key[i] == '\n' || (key[i] == '\t' && i != (int)strlen(kind)) ? ' ' : key[i];
    }
    uint64_t at = hash_bytes(key, strlen(key), UINT64_C(0xcbf29ce484222325)) >> 20 & (CENSUS_SLOTS - 1);
    while (entries[at].key != NULL && strcmp(entries[at].key, key) != 0)
    {
        at = (at + 1) & (CENSUS_SLOTS - 1);
    }
    Entry* const e = &entries[at];
    if (e->key == NULL)
    {
        e->key = strdup(key);
        e->file = strdup(file_name);
    }
    if (e->last != statement)
    {
        e->last = statement;
        e->count += 1;
        e->distinct += is_new ? 1u : 0u;
    }
}

static bool word_byte(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '.' || c == '$' || c == '@';
}

static const char* skip_space(const char* p, const char* end)
{
    while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || (*p == '#' && (p[-1] == '\n'))))
    {
        if (*p == '#')
        {
            while (p < end && *p != '\n')
            {
                p += 1;
            }
        }
        else
        {
            p += 1;
        }
    }
    return p;
}

// Appends the string literal at P to TEXT with its escapes resolved. Returns the place behind it.
static const char* read_string(const char* p, const char* end, char* text, size_t* n)
{
    p += 1;
    while (p < end && *p != '"')
    {
        char c = *p;
        if (c == '\\' && p + 1 < end)
        {
            p += 1;
            c = *p;
            c = c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c;
            if (c >= '0' && c <= '7')
            {
                int v = 0;
                for (int k = 0; k < 3 && *p >= '0' && *p <= '7'; k += 1)
                {
                    v = v * 8 + (*p - '0');
                    p += 1;
                }
                p -= 1;
                c = (char)v;
            }
        }
        if (*n + 1 >= CENSUS_TEXT)
        {
            die("a text of more than 1 MiB");
        }
        text[*n] = c;
        *n += 1;
        p += 1;
    }
    text[*n] = 0;
    return p < end ? p + 1 : p;
}

// The end of the balanced parentheses at P.
static const char* skip_parens(const char* p, const char* end)
{
    int depth = 0;
    do
    {
        if (*p == '"' || *p == '\'')
        {
            const char q = *p;
            p += 1;
            while (p < end && *p != q)
            {
                p += *p == '\\' ? 2 : 1;
            }
        }
        depth += *p == '(' || *p == '[' || *p == '{' ? 1 : *p == ')' || *p == ']' || *p == '}' ? -1 : 0;
        p += 1;
    }
    while (p < end && depth > 0);
    return p;
}

typedef struct Statement Statement;
struct Statement
{
    size_t text;
    size_t outs;
    size_t parts; // operands
    bool extended;
};

static bool is_register(const char* w, size_t n)
{
    static const char* const names[] = {
        "ax", "bx", "cx", "dx", "si", "di", "bp", "sp", "al", "ah", "bl", "bh", "cl", "ch", "dl", "dh", "sil", "dil", "bpl", "spl", "ip", "eip", "rip", "eflags", "flags",
    };
    bool is = false;
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]) && !is; i += 1)
    {
        const size_t k = strlen(names[i]);
        is = (n == k && memcmp(w, names[i], k) == 0) || (n == k + 1 && (w[0] == 'e' || w[0] == 'r') && memcmp(w + 1, names[i], k) == 0);
    }
    return is;
}

// Counts the lines of the text: labels, prefixes, instructions and directives.
static void count_text(const char* t, size_t n, bool extended)
{
    static const char* const prefixes[] = { "lock", "rep", "repe", "repz", "repne", "repnz", "data16", "data32", "addr32", "cs", "ds", "es", "fs", "gs", "ss", "notrack", "rex64", "xacquire", "xrelease" };
    char* const s = malloc(n + 2);
    size_t m = 0;
    int second = 0; // inside the second alternative of {att|intel}
    for (size_t i = 0; i < n; i += 1)
    {
        const bool escaped = extended && t[i] == '%' && i + 1 < n && (t[i + 1] == '{' || t[i + 1] == '|' || t[i + 1] == '}');
        if (escaped)
        {
            s[m++] = t[i + 1];
            i += 1;
        }
        else if (extended && t[i] == '{')
        {
            second = 0;
        }
        else if (extended && t[i] == '|')
        {
            second = 1;
        }
        else if (extended && t[i] == '}')
        {
            second = 0;
        }
        else if (second == 0)
        {
            s[m++] = t[i];
        }
    }
    s[m] = '\n';
    s[m + 1] = 0;
    // Comments go: # and // to the line's end, and /* */.
    for (size_t i = 0; i < m; i += 1)
    {
        if (s[i] == '#' || (s[i] == '/' && s[i + 1] == '/'))
        {
            while (i < m && s[i] != '\n')
            {
                s[i] = ' ';
                i += 1;
            }
        }
        else if (s[i] == '/' && s[i + 1] == '*')
        {
            while (i < m && !(s[i] == '*' && s[i + 1] == '/'))
            {
                s[i] = ' ';
                i += 1;
            }
            s[i] = ' ';
            s[i + 1] = ' ';
        }
    }
    int section = 0;
    size_t code = 0;
    const char* p = s;
    const char* const end = s + m + 1;
    while (p < end)
    {
        const char* e = p;
        bool quoted = false;
        while (e < end && ((*e != '\n' && *e != ';') || quoted))
        {
            quoted = *e == '"' ? !quoted : *e == '\n' ? false : quoted;
            e += 1;
        }
        bool words = true;
        while (words)
        {
            while (p < e && (*p == ' ' || *p == '\t' || *p == '\r'))
            {
                p += 1;
            }
            const char* w = p;
            while (p < e && (word_byte(*p) || *p == '%'))
            {
                p += 1;
            }
            const size_t k = (size_t)(p - w);
            const char* const after = p;
            while (p < e && *p == ' ')
            {
                p += 1;
            }
            bool prefix = false;
            for (size_t i = 0; i < sizeof(prefixes) / sizeof(prefixes[0]) && !prefix; i += 1)
            {
                prefix = k == strlen(prefixes[i]) && memcmp(w, prefixes[i], k) == 0;
            }
            if (k == 0)
            {
                words = false;
            }
            else if (after < e && *after == ':')
            {
                note("label", w[0] >= '0' && w[0] <= '9' ? "numeric" : "named", w[0] >= '0' && w[0] <= '9' ? 7 : 5);
                p = after + 1;
            }
            else if (prefix)
            {
                note(section != 0 ? "section" : "prefix", w, k);
                code += 1;
            }
            else
            {
                const bool directive = w[0] == '.';
                const bool pop = k == 11 && memcmp(w, ".popsection", 11) == 0;
                const bool push = k == 12 && memcmp(w, ".pushsection", 12) == 0;
                const bool previous = k == 9 && memcmp(w, ".previous", 9) == 0;
                const bool other = k == 8 && memcmp(w, ".section", 8) == 0;
                const char* const kind = memchr(w, '%', k) != NULL ? "built mnemonic" : directive ? "directive" : "instruction";
                note(section != 0 && !pop && !previous ? "section" : kind, w, k);
                if (directive && k == 8 && memcmp(w, ".p2align", 8) == 0)
                {
                    note("alignment", code == 0 ? "in front of the code" : "behind code", code == 0 ? 20 : 11);
                }
                code += directive && !(k == 5 && memcmp(w, ".byte", 5) == 0) ? 0u : 1u;
                section += push || other ? 1 : 0;
                section -= (pop || previous) && section > 0 ? 1 : 0;
                words = false;
            }
        }
        p = e + 1;
    }
    // References: %0, %b1, %[name], %%reg.
    for (size_t i = 0; i < m && extended; i += 1)
    {
        if (s[i] == '%' && s[i + 1] == '%')
        {
            size_t k = i + 2;
            while (word_byte(s[k]))
            {
                k += 1;
            }
            note("literal register", s + i + 2, k - i - 2);
            i = k - 1;
        }
        else if (s[i] == '%')
        {
            const char c = s[i + 1];
            const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
            const char next = letter ? s[i + 2] : c;
            const bool operand = (next >= '0' && next <= '9') || next == '[';
            if (operand)
            {
                note("modifier", letter ? &s[i + 1] : "none", letter ? 1 : 4);
                size_t k = i + 1 + (letter ? 1u : 0u);
                while (s[k] >= '0' && s[k] <= '9')
                {
                    k += 1;
                }
                while (next == '[' && s[k] != ']' && k < m)
                {
                    k += 1;
                }
                k += next == '[' ? 1u : 0u;
                const bool before = i > 0 && word_byte(s[i - 1]) && s[i - 1] != '$' && s[i - 1] != '.';
                if (before || word_byte(s[k]))
                {
                    note("reference in a word", before && word_byte(s[k]) ? "both sides" : before ? "behind text" : "in front of text", before && word_byte(s[k]) ? 10 : before ? 11 : 16);
                }
            }
            else
            {
                note("escape", s + i, 2);
            }
        }
    }
    free(s);
}

static void count_constraint(const char* c, size_t n, bool output)
{
    note(output ? "output constraint" : "input constraint", c, n);
    size_t alternatives = 0;
    for (size_t i = 0; i < n; i += 1)
    {
        if (c[i] == '[')
        {
            note("letter", "[name]", 6);
            while (i < n && c[i] != ']')
            {
                i += 1;
            }
        }
        else if (c[i] == '@')
        {
            note("letter", "@cc", 3);
            i = n;
        }
        else if (c[i] >= '0' && c[i] <= '9')
        {
            note("letter", "digit", 5);
        }
        else if (c[i] == 'Y' || c[i] == 'W' || c[i] == 'B' || c[i] == 'j')
        {
            note("letter", c + i, i + 1 < n ? 2 : 1);
            i += 1;
        }
        else
        {
            note("letter", c + i, 1);
        }
        alternatives += i < n && c[i] == ',' ? 1u : 0u;
    }
    if (alternatives != 0)
    {
        note("form", "alternatives", 12);
    }
}

// Reads the statement whose parentheses begin at P. ONLY_HASH says that nothing is counted yet.
static uint64_t read_statement(const char* p, const char* end, char* text, bool only_hash, bool in_function, bool is_goto, bool is_volatile)
{
    uint64_t h = UINT64_C(0xcbf29ce484222325);
    size_t n = 0;
    size_t literals = 0;
    p = skip_space(p + 1, end);
    while (p < end && *p == '"')
    {
        p = skip_space(read_string(p, end, text, &n), end);
        literals += 1;
    }
    h = hash_bytes(text, n, h);
    const bool extended = p < end && *p == ':';
    if (!only_hash)
    {
        count_text(text, n, extended);
        note("form", !in_function ? "file scope" : !extended ? "basic" : n == 0 ? "empty text" : "extended", !in_function ? 10 : !extended ? 5 : n == 0 ? 10 : 8);
        if (is_goto)
        {
            note("form", "goto", 4);
        }
        note("form", is_volatile ? "says volatile" : "without volatile", is_volatile ? 13 : 16);
        const char* const size = n <= 64 ? "text up to 64 bytes" : n <= 256 ? "text up to 256 bytes" : n <= 512 ? "text up to 512 bytes" : n <= 4096 ? "text up to 4096 bytes" : "text over 4096 bytes";
        note("size", size, strlen(size));
        const char* const count = literals <= 1 ? "1 literal" : literals <= 4 ? "2 to 4 literals" : literals <= 16 ? "5 to 16 literals" : "over 16 literals";
        note("size", count, strlen(count));
    }
    int part = 0;
    size_t outs = 0;
    size_t operands = 0;
    while (p < end && *p != ')')
    {
        if (*p == ':')
        {
            part += 1;
            p += 1;
        }
        else if (*p == ',')
        {
            p += 1;
        }
        else if (*p == '[')
        {
            if (!only_hash)
            {
                note("form", "named operand", 13);
            }
            while (p < end && *p != ']')
            {
                p += 1;
            }
            p += 1;
        }
        else if (*p == '"')
        {
            size_t k = 0;
            char* const c = text + n + 1;
            while (p < end && *p == '"')
            {
                p = skip_space(read_string(p, end, c, &k), end);
            }
            h = hash_bytes(c, k, h * 31u + (uint64_t)part);
            if (part == 1 || part == 2)
            {
                if (!only_hash)
                {
                    count_constraint(c, k, part == 1);
                }
                outs += part == 1 ? 1u : 0u;
                operands += 1;
                p = p < end && *p == '(' ? skip_parens(p, end) : p;
            }
            else if (part == 3 && !only_hash)
            {
                const size_t at = c[0] == '%' ? 1u : 0u;
                note(is_register(c + at, k - at) || c[at] == 'r' || c[at] == 'e' ? "register clobber" : "clobber", c + at, k - at);
            }
        }
        else
        {
            p = *p == '(' ? skip_parens(p, end) : p + 1;
        }
        p = skip_space(p, end);
    }
    if (!only_hash && extended)
    {
        char what[32];
        const int k = snprintf(what, sizeof(what), "%zu operands", operands);
        note("operands", what, (size_t)k);
        if (outs == 0 && !is_volatile && in_function)
        {
            note("form", "implicitly volatile", 19);
        }
    }
    else if (!only_hash && !is_volatile && in_function)
    {
        note("form", "implicitly volatile", 19);
    }
    return h;
}

static bool is_word(const char* p, const char* end, const char* w)
{
    const size_t n = strlen(w);
    return (size_t)(end - p) > n && memcmp(p, w, n) == 0 && !word_byte(p[n]);
}

static void count_file(const char* b, size_t size, char* text)
{
    const char* const end = b + size;
    const char* p = b + 1;
    const char* last = b; // the last byte that isn't white space
    int depth = 0;
    bool of_register = false; // since the last ; { or } there was `register`
    const char* outer = b;    // the end of the outermost statement so far
    while (p < end)
    {
        const char c = *p;
        if (c == '#' && p[-1] == '\n')
        {
            while (p < end && *p != '\n')
            {
                p += 1;
            }
        }
        else if (c == '"' || c == '\'')
        {
            p += 1;
            while (p < end && *p != c)
            {
                p += *p == '\\' ? 2 : 1;
            }
            last = p;
            p += 1;
        }
        else if (word_byte(c))
        {
            const char* const w = p;
            while (p < end && word_byte(*p))
            {
                p += 1;
            }
            const size_t k = (size_t)(p - w);
            of_register = of_register || (k == 8 && memcmp(w, "register", 8) == 0);
            if ((k == 3 && memcmp(w, "asm", 3) == 0) || (k == 5 && memcmp(w, "__asm", 5) == 0) || (k == 7 && memcmp(w, "__asm__", 7) == 0))
            {
                bool is_goto = false;
                bool is_volatile = false;
                p = skip_space(p, end);
                bool more = true;
                while (more)
                {
                    static const char* const q[] = { "volatile", "__volatile__", "__volatile", "goto", "inline", "__inline__", "__inline" };
                    more = false;
                    for (int i = 0; i < 7 && !more; i += 1)
                    {
                        if (is_word(p, end, q[i]))
                        {
                            is_volatile = is_volatile || i < 3;
                            is_goto = is_goto || i == 3;
                            p = skip_space(p + strlen(q[i]), end);
                            more = true;
                        }
                    }
                }
                // Behind these a statement begins; behind anything else the name of a symbol or register.
                const bool starts = *last == ';' || *last == '{' || *last == '}' || *last == ')' || *last == ':' || last == b || is_goto || is_volatile || (last >= b + 3 && memcmp(last - 3, "else", 4) == 0) || (last >= b + 1 && memcmp(last - 1, "do", 2) == 0);
                const bool names = *last == ')' && depth == 0;
                if (p < end && *p == '(' && starts && !names)
                {
                    statement += 1;
                    is_new = false;
                    const uint64_t h = read_statement(p, end, text, true, depth > 0, is_goto, is_volatile) | 1u;
                    uint64_t at = h >> 17 & (CENSUS_SLOTS - 1);
                    while (seen[at] != 0 && seen[at] != h)
                    {
                        at = (at + 1) & (CENSUS_SLOTS - 1);
                    }
                    is_new = seen[at] == 0;
                    seen[at] = h;
                    note("total", "statements", 10);
                    (void)read_statement(p, end, text, false, depth > 0, is_goto, is_volatile);
                    // An operand can be a statement expression with an `asm` of its own.
                    const char* const behind = skip_parens(p, end);
                    if (w < outer)
                    {
                        note("form", "inside another's operand", 24);
                    }
                    outer = behind > outer ? behind : outer;
                    p += 1;
                }
                else if (p < end && *p == '(' && of_register)
                {
                    size_t n = 0;
                    const char* const s = skip_space(p + 1, end);
                    if (*s == '"')
                    {
                        (void)read_string(s, end, text, &n);
                        statement += 1;
                        is_new = true;
                        note(depth > 0 ? "local register variable" : "global register variable", text, n);
                    }
                    p = skip_parens(p, end);
                }
                else
                {
                    // A symbol's name, or a word that isn't the keyword. The byte in front tells them apart.
                    statement += 1;
                    is_new = false;
                    const char what[2] = { *last > ' ' ? *last : ' ', 0 };
                    note(p < end && *p == '(' ? "no statement, with parentheses, behind" : "no statement, behind", what, 1);
                }
            }
            last = p - 1;
        }
        else
        {
            depth += c == '{' ? 1 : c == '}' ? -1 : 0;
            of_register = of_register && c != ';' && c != '{' && c != '}';
            last = c == ' ' || c == '\t' || c == '\n' || c == '\r' ? last : p;
            p += 1;
        }
    }
}

static int by_kind_and_count(const void* a, const void* b)
{
    const Entry* const x = a;
    const Entry* const y = b;
    const size_t kx = strcspn(x->key, "\t");
    const size_t ky = strcspn(y->key, "\t");
    const int kind = strncmp(x->key, y->key, kx < ky ? kx : ky);
    return kind != 0 ? kind : kx != ky ? (kx < ky ? -1 : 1) : x->count != y->count ? (x->count > y->count ? -1 : 1) : strcmp(x->key, y->key);
}

int main(int argc, char** argv)
{
    char path[4096];
    char* const text = malloc(CENSUS_TEXT * 2u);
    uint64_t files = 0;
    if (argc != 2 || text == NULL)
    {
        die("usage: asm_census GROUP < LIST > OUT.tsv");
    }
    while (fgets(path, sizeof(path), stdin) != NULL)
    {
        path[strcspn(path, "\n")] = 0;
        FILE* const f = fopen(path, "rb");
        if (f == NULL)
        {
            die(path);
        }
        fseek(f, 0, SEEK_END);
        const size_t size = (size_t)ftell(f);
        rewind(f);
        char* const b = malloc(size + 64);
        b[0] = '\n';
        if (fread(b + 1, 1, size, f) != size)
        {
            die(path);
        }
        memset(b + 1 + size, 0, 32);
        fclose(f);
        const char* const slash = strrchr(path, '/');
        file_name = slash != NULL ? slash + 1 : path;
        count_file(b, size + 1, text);
        free(b);
        files += 1;
    }
    size_t used = 0;
    for (size_t i = 0; i < CENSUS_SLOTS; i += 1)
    {
        if (entries[i].key != NULL)
        {
            entries[used] = entries[i];
            used += 1;
        }
    }
    qsort(entries, used, sizeof(entries[0]), by_kind_and_count);
    printf("%s\ttotal\tfiles\t%llu\t\t\n", argv[1], (unsigned long long)files);
    for (size_t i = 0; i < used; i += 1)
    {
        printf("%s\t%s\t%llu\t%llu\t%s\n", argv[1], entries[i].key, (unsigned long long)entries[i].count, (unsigned long long)entries[i].distinct, entries[i].file);
    }
    return 0;
}
