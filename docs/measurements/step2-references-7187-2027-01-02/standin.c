// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2027 David Gonzalez Martin. See LICENSE and README.md.
// Test double for check.c's candidate interface only. Never a source of
// golden answers. It reads neither the matrix nor the input source text.
// Accept just the fixture grammar with a leading cc subcommand.
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static bool same(const char* a, const char* b)
{
    return strcmp(a, b) == 0;
}

static bool fault(const char* name)
{
    const char* value = getenv("BUSTER_FAULT");
    return value && same(value, name);
}

int main(int argc, char** argv)
{
    char* kept[320];
    char* args[336];
    int count = 0;
    int defs = 0;
    int n = 0;
    bool target = false;
    bool optimized = false;
    bool code = false;
    char* last = "";
    if (argc < 3 || argc > 320 || !same(argv[1], "cc") || !getenv("PLAN_CC") || !getenv("PLAN_OPT") || !getenv("SEARCH_OPT"))
    {
        fputs("standin needs the three driver paths and cc\n", stderr);
        exit(2);
    }
    for (int i = 2; i < argc; i += 1)
    {
        char* a = argv[i];
        if (same(a, "-I") || same(a, "-U") || same(a, "-D") || same(a, "-isystem") || same(a, "-iquote") || same(a, "-o"))
        {
            if (i + 1 == argc)
            {
                exit(2);
            }
            defs += same(a, "-D");
            kept[count++] = a;
            i += 1;
            kept[count++] = argv[i];
        }
        else if (strncmp(a, "-f", 2) == 0)
        {
            last = a;
        }
        else
        {
            defs += strncmp(a, "-D", 2) == 0;
            target |= strncmp(a, "-m", 2) == 0;
            optimized |= same(a, "-O2");
            code |= same(a, "object.c");
            kept[count++] = a;
        }
    }
    const bool pic = same(last, "-fpic") || same(last, "-fPIC");
    const bool pie = same(last, "-fpie") || same(last, "-fPIE");
    if (pie && defs > 249 && !fault("overflow"))
    {
        // Explicit outputs only. Clang can take all the user definitions.
        args[n++] = "clang";
        args[n++] = "-fno-pic";
        args[n++] = "-U__tune_k8__";
        args[n++] = last;
    }
    else
    {
        args[n++] = optimized ? getenv("SEARCH_OPT") : target && !fault("cc") ? getenv("PLAN_OPT") : getenv("PLAN_CC");
        if (pic && !fault("pic"))
        {
            args[n++] = last;
        }
        if (pie && !(optimized && fault("lose-o2-pie")))
        {
            const bool big = same(last, "-fPIE") || fault("level");
            args[n++] = big ? "-D__pie__=2" : "-D__pie__=1";
            args[n++] = big ? "-D__PIE__=2" : "-D__PIE__=1";
            args[n++] = big ? "-D__pic__=2" : "-D__pic__=1";
            args[n++] = big ? "-D__PIC__=2" : "-D__PIC__=1";
        }
    }
    for (int i = 0; i < count; i += 1)
    {
        char* a = kept[i];
        if (fault("drop") && defs == 253 && pie && same(a, "-DBUSTER_D212=1212"))
        {
            continue;
        }
        if (fault("target") && same(a, "-march=znver5"))
        {
            a = "-march=x86-64-v4";
        }
        if (fault("bytes") && code && same(a, "-march=x86-64-v3"))
        {
            a = "-march=x86-64-v2";
        }
        args[n++] = a;
    }
    if (fault("precedence") && pie)
    {
        args[n++] = same(last, "-fpie") ? "-D__PIE__=1" : "-D__PIE__=2";
    }
    args[n] = NULL;
    execvp(args[0], args);
    perror("standin");
    return 2;
}
