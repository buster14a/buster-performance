// Standalone test oracle. One character at a time, longest-match search,
// validated strtoull / strtod, no vector scanner or interner routines.
#include "text.h"
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

static unsigned bucket(const uint8_t* s, unsigned n)
{
    unsigned v = 5381;
    for (unsigned i = 0; i < n; ++i)
    {
        v = v * 33 + s[i];
    }
    return v;
}

static bool grow(TNames* a)
{
    unsigned size = a->capacity ? 2 * a->capacity : 256;
    TEntry* e = calloc(size, sizeof(*e));
    unsigned* h = calloc(size, sizeof(*h));
    bool ok = e && h;
    if (ok)
    {
        for (unsigned j = T_CODE; j < a->count; ++j)
        {
            e[j] = a->entry[j];
            unsigned i = bucket(e[j].spelling, e[j].length) % size;
            while (h[i])
            {
                i = (i + 1) % size;
            }
            h[i] = j;
        }
        free(a->entry);
        free(a->slots);
        a->entry = e;
        a->slots = h;
        a->capacity = size;
    }
    else
    {
        free(e);
        free(h);
    }
    return ok;
}
static unsigned intern(TNames* a, TEntry e)
{
    unsigned id = 0;
    if (a->count * 2 < a->capacity || grow(a))
    {
        unsigned i = bucket(e.spelling, e.length) % a->capacity;
        while (a->slots[i])
        {
            TEntry* old = &a->entry[a->slots[i]];
            if (old->length == e.length && !memcmp(old->spelling, e.spelling, e.length))
            {
                id = a->slots[i];
                break;
            }
            i = (i + 1) % a->capacity;
        }
        if (!id)
        {
            id = a->count++;
            a->slots[i] = id;
            a->entry[id] = e;
        }
    }
    return id;
}
bool plain_init(TNames* a)
{
    *a = (TNames){.count = T_CODE};
    bool ok = grow(a);
    for (unsigned j = T_CODE; j < T_LIMIT && ok; ++j)
    {
        TEntry e = {(const uint8_t*)t_label[j], 0, strlen(t_label[j]), j};
        ok = intern(a, e) == j;
    }
    return ok;
}

static bool blank(uint8_t c)
{
    return c == ' ' || c == '\r' || c == '\t';
}
static bool comment(const uint8_t* s, unsigned n, unsigned i)
{
    return i + 1 < n && s[i] == '/' && s[i + 1] == '/' && (!i || blank(s[i - 1]) || s[i - 1] == '\n');
}
static int read_escape(const uint8_t* s, unsigned n, unsigned* i, uint64_t* value)
{
    static const char keys[] = "qntr0\\/";
    static const uint8_t values[] = {'"', '\n', '\t', '\r', 0, '\\', '/'};
    unsigned at = *i;
    int err = TX_ESCAPE;
    if (at < n && s[at])
    {
        char c = s[at++];
        const char* f = strchr(keys, c);
        if (f)
        {
            *value = values[f - keys];
            err = 0;
        }
        else if (c == 'x' || (c == 'u' && at < n && s[at++] == '{'))
        {
            unsigned start = at;
            while (at < n && at - start < (c == 'x' ? 2u : 6u) && isxdigit(s[at]))
            {
                ++at;
            }
            char text[7] = {0};
            memcpy(text, s + start, at - start);
            unsigned number = strtoul(text, NULL, 16);
            if ((c == 'x' && at - start == 2) ||
                (c == 'u' && at > start && at < n && s[at++] == '}' && number <= 1114111 && (number < 55296 || number > 57343)))
            {
                err = 0;
                *value = number;
            }
        }
    }
    *i = at;
    return err;
}
static int read_quote(const uint8_t* s, unsigned n, unsigned* cursor, uint64_t* value)
{
    unsigned i = *cursor;
    unsigned delimiter = s[i++];
    int err = 0;
    if (delimiter == '\'')
    {
        if (i == n || s[i] == '\n' || s[i] == '"' || s[i] > 127)
        {
            err = TX_CHAR;
        }
        else
        {
            *value = s[i++];
            if (*value == '\\')
            {
                err = read_escape(s, n, &i, value);
            }
            if (!err && (i == n || s[i++] != delimiter))
            {
                err = TX_CHAR;
            }
        }
    }
    else
    {
        bool closed = false;
        while (i < n && !err && !closed)
        {
            if (s[i] == '\n' || comment(s, n, i))
            {
                err = TX_STRING;
            }
            else if (s[i++] == '\\')
            {
                uint64_t ignored = 0;
                err = read_escape(s, n, &i, &ignored);
            }
            else
            {
                closed = s[i - 1] == delimiter;
            }
        }
        if (!closed && !err)
        {
            err = TX_STRING;
        }
    }
    *cursor = i;
    return err;
}

static bool digits(const uint8_t* s, unsigned n, unsigned* index, unsigned base)
{
    unsigned i = *index, start = i;
    bool last = false;
    while (i < n)
    {
        if (s[i] == '_' && last)
        {
            last = false;
        }
        else if ((isdigit(s[i]) && (unsigned)(s[i] - '0') < base) || (base == 16 && isxdigit(s[i])))
        {
            last = true;
        }
        else
        {
            break;
        }
        ++i;
    }
    *index = i;
    return i > start && last;
}

static int read_number(const uint8_t* s, unsigned n, unsigned* cursor, TEntry* e)
{
    unsigned i = *cursor;
    unsigned base = 10;
    if (s[i] == '0' && i + 1 < n)
    {
        switch (s[i + 1])
        {
            case 'x':
                base = 16;
                break;
            case 'b':
                base = 2;
                break;
            case 'o':
                base = 8;
                break;
            default:
                break;
        }
        if (base != 10)
        {
            i += 2;
        }
    }
    unsigned start = i;
    bool ok = digits(s, n, &i, base);
    if (base == 10 && i + 1 < n && s[i] == '.' && isdigit(s[i + 1]))
    {
        ++i;
        ok = ok && digits(s, n, &i, 10);
        e->kind = T_REAL;
    }
    if (base == 10 && i < n && (s[i] == 'E' || s[i] == 'e'))
    {
        ++i;
        if (i < n && (s[i] == '+' || s[i] == '-'))
        {
            ++i;
        }
        ok = ok && digits(s, n, &i, 10);
        e->kind = T_REAL;
    }
    int error = TX_OK;
    if (!ok || (i < n && (isalnum(s[i]) || s[i] == '_')) || (base == 10 && i + 1 < n && s[i] == '.' && isdigit(s[i + 1])))
    {
        error = TX_NUMBER;
    }
    else
    {
        char* b = malloc(i - start + 1);
        unsigned len = 0;
        if (b)
        {
            for (unsigned j = start; j < i; ++j)
            {
                if (s[j] != '_')
                {
                    b[len++] = s[j];
                }
            }
            b[len] = 0;
            if (e->kind == T_REAL)
            {
                double d = strtod(b, NULL);
                memcpy(&e->value, &d, sizeof(d));
            }
            else
            {
                errno = 0;
                e->value = strtoull(b, NULL, base);
                if (errno == ERANGE)
                {
                    error = TX_OVERFLOW;
                }
            }
            free(b);
        }
        else
        {
            error = TX_SPACE;
        }
    }
    *cursor = i;
    return error;
}

bool plain_scan(TNames* a, Tokens* t, const uint8_t* s, unsigned n)
{
    bool ok = t_prepare(t, n), semi = false;
    unsigned i = 0;
    while (ok && i < n)
    {
        if (blank(s[i]) || s[i] == '\n')
        {
            if (s[i++] == '\n')
            {
                semi = false;
            }
        }
        else if (comment(s, n, i))
        {
            while (i < n && s[i] != '\n')
            {
                ++i;
            }
        }
        else
        {
            unsigned start = i;
            int err = 0;
            TEntry e = {.spelling = s + i};
            if (s[i] == '\'' || s[i] == '"')
            {
                e.kind = s[i] == '\'' ? T_CHAR : T_STRING;
                err = read_quote(s, n, &i, &e.value);
            }
            else if (isalpha(s[i]) || s[i] == '_')
            {
                while (i < n && (isalnum(s[i]) || s[i] == '_'))
                {
                    ++i;
                }
                e.kind = T_NAME;
                if (i - start > 63)
                {
                    err = TX_NAME;
                }
            }
            else if (isdigit(s[i]))
            {
                e.kind = T_NUM;
                err = read_number(s, n, &i, &e);
            }
            else
            {
                unsigned length = 0;
                for (unsigned j = T_OPEN; j < T_CODE; ++j)
                {
                    unsigned k = strlen(t_label[j]);
                    if (k > length && k <= n - i && !memcmp(t_label[j], s + i, k))
                    {
                        length = k;
                        e.kind = j;
                    }
                }
                i += length;
                if (!length)
                {
                    err = TX_BYTE;
                }
                if (e.kind == T_SEMI)
                {
                    err = semi ? TX_SEMI : 0;
                    semi = true;
                }
            }
            unsigned id = 0;
            if (e.kind <= T_REAL && !err)
            {
                e.length = i - start;
                id = intern(a, e);
                if (!id)
                {
                    err = TX_SPACE;
                }
                e.kind = a->entry[id].kind;
            }
            if (err)
            {
                t->error = err;
                t->fault = start;
                ok = false;
            }
            else
            {
                t->off[t->count] = start;
                t->kind[t->count] = e.kind;
                t->id[t->count++] = id;
            }
        }
    }
    if (t->capacity)
    {
        t->off[t->count] = n;
        t->kind[t->count] = T_EOF;
    }
    return ok;
}
