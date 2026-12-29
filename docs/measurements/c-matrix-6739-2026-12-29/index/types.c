// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Read the release's GCC builtin type descriptions. Never interpret a selector as a C prototype.
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char key[512];
    char type[512];
} Signature;

static Signature signatures[4096];
static size_t count;

static void check(int ok, const char *why)
{
    if (!ok) {
        fprintf(stderr, "bad type input: %s\n", why);
        exit(1);
    }
}

static void append(char *dst, const char *src)
{
    check(strlen(dst) + strlen(src) < 512, src);
    strcat(dst, src);
}

static const char *find(const char *id)
{
    const char *out = NULL;
    for (size_t i = 0; i < count; ++i) {
        if (strcmp(signatures[i].key, id) == 0) {
            out = signatures[i].type;
            break;
        }
    }
    return out;
}

static void emit(const char *key, const char *shape, const char *file, int line, const char *base)
{
    check(count < sizeof(signatures)/sizeof(signatures[0]), key);
    check(find(key) == NULL, key);
    append(signatures[count].key, key);
    append(signatures[count].type, shape);
    ++count;
    printf("%s\t%s\t%s:%d\t%s\n", key, shape, file, line, base);
}

static void named(const char *file, int line, char *record, int x86)
{
    char *a[32], *p = strchr(record, '(');
    char key[512] = "", shape[512] = "";
    int n = 0;
    check(p != NULL, record);
    *p++ = 0;
    char *arg = strtok(p, "( ,)\n\r\t");
    while (arg) {
        check(n < 32, file);
        for (const char *q = arg; *q; ++q)
            check(isalnum((unsigned char)*q) || *q == '_', arg);
        a[n++] = arg;
        arg = strtok(NULL, "( ,)\n\r\t");
    }
    if (strstr(record, "TYPE_ALIAS")) {
        check(x86 && n == 2, record);
        append(key, a[0]); append(key, "_"); append(key, a[1]);
        const char *alias = find(a[0]);
        check(alias != NULL, a[0]);
        emit(key, alias, file, line, a[0]);
    } else {
        const int ret = x86 ? 0 : 1;
        const int variadic = strstr(record, "_VAR_") != NULL;
        check(n > ret, record);
        if (!x86) {
            const char *arity = strrchr(record, '_');
            check(arity && atoi(arity + 1) == n - 2, record);
            append(key, a[0]);
        } else {
            append(key, a[0]);
            append(key, "_FTYPE");
            if (n == 1) append(key, "_VOID");
            for (int i = 1; i < n; ++i) {
                append(key, "_");
                append(key, a[i]);
            }
        }
        append(shape, a[ret]); append(shape, "(");
        for (int i = ret + 1; i < n; ++i) {
            if (i != ret + 1) append(shape, ",");
            append(shape, a[i]);
        }
        if (variadic) append(shape, n == ret + 1 ? "..." : ",...");
        if (n == ret + 1 && !variadic) append(shape, "void");
        append(shape, ")");
        emit(key, shape, file, line, "-");
    }
}

static void parse(const char *file, int x86)
{
    char buf[8192];
    FILE *f = fopen(file,"r");
    int line = 0;
    check(f != NULL, file);
    while (fgets(buf, sizeof buf, f)) {
        const int start = ++line;
        if (strncmp(buf,"DEF_FUNCTION_TYPE",17) != 0) continue;
        while (!strchr(buf, ')')) {
            size_t cap = sizeof buf - strlen(buf);
            check(cap >= 2 && fgets(buf + strlen(buf), (int)cap, f) != NULL, file);
            ++line;
        }
        named(file, start, buf, x86);
    }
    check(!ferror(f) && fclose(f) == 0, file);
}

static void redirects(const char *file)
{
    FILE *f = fopen(file,"r");
    char buf[8192];
    int line = 0;
    check(f != NULL, file);
    while (fgets(buf,sizeof buf,f)) {
        ++line;
        if (strncmp(buf,"#define MULTI_ARG_",18) != 0) continue;
        char key[512], target[512];
        check(sscanf(buf, "#define %511s %511s",key,target) == 2, buf);
        const char *shape = find(target);
        check(shape != NULL, target);
        emit(key, shape, file, line, target);
    }
    check(!ferror(f) && fclose(f) == 0, file);
}

int main(void)
{
    puts("gcc_key\tsymbolic_signature\tdefinition\talias_of");
    parse("builtin-types.def", 0);
    parse("config/i386/i386-builtin-types.def", 1);
    redirects("config/i386/i386-builtins.h");
    check(!ferror(stdout), "stdout");
    return 0;
}
