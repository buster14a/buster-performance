// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Standalone reader for the #5715 prototype. Reuse the pinned wf_tokfuzz
// tokenizer only on the two external -E -P streams. Buster gives us boundaries.
// The runner must check process status and reference validity before calling.
#define main wf_tokfuzz_main
#include "tokfuzz.c"
#undef main

#define BUSTER_PROBE_LIMIT (4 * 1024 * 1024)

typedef struct Stream Stream;
struct Stream
{
    char* bytes;
    size_t size;
    uint32_t count;
};

static char token_class(const char* p, size_t n)
{
    size_t i = 0;
    if (n > 1 && (p[0] == 'U' || p[0] == 'L' || p[0] == 'u'))
    {
        i = n > 2 && p[0] == 'u' && p[1] == '8' ? 2 : 1;
    }
    char kind;
    if (p[i] == '"' || p[i] == '\'')
    {
        kind = p[i] == '"' ? 'S' : 'C';
    }
    else if (tf_is_ident_start((unsigned char)p[0]))
    {
        kind = 'I';
    }
    else
    {
        const bool number = isdigit((unsigned char)p[0]) || (n > 1 && p[0] == '.' && isdigit((unsigned char)p[1]));
        kind = number ? 'N' : 'P';
    }
    return kind;
}

// wf_tokfuzz deliberately skips directives and stray # tokens. In this
// relation the only bytes which can disappear between tokens are whitespace.
static bool whitespace(const char* s, size_t start, size_t end)
{
    bool ok = start <= end;
    for (size_t i = start; ok && i < end; i += 1)
    {
        ok = isspace((unsigned char)s[i]) != 0;
    }
    return ok;
}

static bool reference(const char* path, Stream* out)
{
    size_t size;
    char* const text = tf_read_file(path, BUSTER_PROBE_LIMIT, &size, NULL);
    TfToken* tokens = NULL;
    uint32_t count = 0;
    bool ok = text != NULL && !memchr(text, 0, size) && tf_tokenize(text, size, &tokens, &count) && count > 0;
    FILE* const file = open_memstream(&out->bytes, &out->size);
    ok = ok && file != NULL && fputs("PP1\n", file) >= 0;
    size_t pos = 0;
    for (uint32_t i = 0; ok && i < count; i += 1)
    {
        const TfToken t = tokens[i];
        const char* const p = text + t.offset;
        ok = t.length > 0 && t.offset + t.length <= size && whitespace(text, pos, t.offset) &&
             !memchr(p, '\n', t.length) && fprintf(file, "%c\t%.*s\n", token_class(p, t.length), (int)t.length, p) > 0;
        pos = t.offset + t.length;
    }
    if (file != NULL)
    {
        ok = ok && whitespace(text, pos, size) && fputs("END\n", file) >= 0 && !ferror(file);
        ok = fclose(file) == 0 && ok;
    }
    out->count = count;
    free(tokens);
    free(text);
    return ok;
}

static bool trace(const char* path, Stream* out)
{
    out->bytes = tf_read_file(path, 4 * BUSTER_PROBE_LIMIT + 8, &out->size, NULL);
    const char* const p = out->bytes;
    bool ok = p != NULL && out->size > 8 && !memchr(p, 0, out->size) && !memcmp(p, "PP1\n", 4) &&
              !memcmp(p + out->size - 4, "END\n", 4);
    size_t pos = 4;
    while (ok && pos < out->size - 4)
    {
        const char* const end = memchr(p + pos, '\n', out->size - 4 - pos);
        ok = end != NULL && end - (p + pos) >= 3 && strchr("ICNSP", p[pos]) != NULL && p[pos + 1] == '\t';
        if (ok)
        {
            out->count += 1;
            pos = (size_t)(end - p) + 1;
        }
    }
    return ok && out->count > 0;
}

static bool same(const Stream* a, const Stream* b)
{
    return a->size == b->size && !memcmp(a->bytes, b->bytes, a->size);
}

static void difference(const Stream* a, const Stream* b)
{
    size_t pos = 4;
    size_t start = pos;
    uint32_t index = 1;
    while (pos < a->size && pos < b->size && a->bytes[pos] == b->bytes[pos])
    {
        if (a->bytes[pos] == '\n')
        {
            start = pos + 1;
            index += 1;
        }
        pos += 1;
    }
    const size_t n = strcspn(a->bytes + start, "\n");
    const size_t m = strcspn(b->bytes + start, "\n");
    printf(" token=%u expected=[%.*s] actual=[%.*s]", index, (int)n, a->bytes + start, (int)m, b->bytes + start);
}

static int compare(int argc, char** argv)
{
    Stream clang = { 0 };
    Stream gcc = { 0 };
    Stream buster = { 0 };
    int result = 2;
    if (argc != 4)
    {
        fprintf(stderr, "usage: judge clang.i gcc.i buster.trace\n");
    }
    else if (!reference(argv[1], &clang) || !reference(argv[2], &gcc))
    {
        puts("INVALID REFERENCE");
    }
    else if (!same(&clang, &gcc))
    {
        printf("TRIAGE clang/gcc");
        difference(&clang, &gcc);
        putchar('\n');
    }
    else if (!trace(argv[3], &buster))
    {
        puts("INVALID TRACE");
    }
    else
    {
        const bool c = same(&clang, &buster);
        const bool g = same(&gcc, &buster);
        result = c && g ? 0 : 1;
        printf("%s tokens=%u clang=%s gcc=%s", result ? "MISMATCH" : "PASS", buster.count, c ? "equal" : "different", g ? "equal" : "different");
        if (result)
        {
            difference(&clang, &buster);
        }
        putchar('\n');
    }
    free(clang.bytes);
    free(gcc.bytes);
    free(buster.bytes);
    return result;
}

#ifndef BUSTER_PROBE_RUN
int main(int argc, char** argv)
{
    return compare(argc, argv);
}
#endif
