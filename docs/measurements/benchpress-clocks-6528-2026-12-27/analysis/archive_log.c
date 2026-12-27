// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// One-off parser for archived wf_bench --sweep run.log files.

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define BUSTER_LINE_BYTES 512u
#define BUSTER_PADS "0,528,1056,1584,2112,2640,3168,3232,3696,"
#define BUSTER_CORPORA "sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk,headers,"
#define BUSTER_STARTS(line, length, prefix) ((length) >= sizeof(prefix) - 1u && memcmp((line), (prefix), sizeof(prefix) - 1u) == 0)

static int read_line(FILE* stream, char* line, size_t size, size_t* length, bool* too_long)
{
    size_t used = 0u;
    *too_long = false;
    int ch = fgetc(stream);
    while (ch != EOF && ch != '\n')
    {
        *too_long = *too_long || used + 1u >= size;
        if (used + 1u < size)
        {
            line[used] = (char)ch;
            used += 1u;
        }
        ch = fgetc(stream);
    }
    *length = used;
    line[used] = '\0';
    const bool cut = ch == EOF && used != 0u;
    return ferror(stream) != 0 || cut ? -1 : (ch == '\n' ? 1 : 0);
}

static bool listed(const char* list, const char* text, size_t length)
{
    const char* at = list;
    while (*at != '\0' && (strcspn(at, ",") != length || memcmp(at, text, length) != 0))
    {
        at += strcspn(at, ",") + 1;
    }
    return *at != '\0';
}

static bool take_literal(const char* line, size_t length, size_t* at, const char* literal)
{
    const size_t count = strlen(literal);
    const bool ok = *at <= length && count <= length - *at && memcmp(line + *at, literal, count) == 0;
    *at += ok ? count : 0u;
    return ok;
}

static bool take_digits(const char* line, size_t length, size_t* at, uint64_t limit, size_t* digits, uint64_t* value)
{
    uint64_t number = 0u;
    size_t count = 0u;
    bool ok = true;
    while (ok && *at < length && line[*at] >= '0' && line[*at] <= '9')
    {
        const uint64_t digit = (uint64_t)(line[*at] - '0');
        ok = number <= (limit - digit) / 10u;
        number = ok ? number * 10u + digit : number;
        *at += 1u;
        count += 1u;
    }
    *digits = count;
    *value = number;
    return ok;
}

static bool take_seconds(const char* line, size_t length, size_t* at, uint64_t* value)
{
    size_t whole_digits = 0u;
    uint64_t whole = 0u;
    bool ok = take_digits(line, length, at, UINT64_MAX, &whole_digits, &whole) && whole_digits != 0u;
    ok = ok && *at + 3u <= length && line[*at] == '.' && line[*at + 1u] >= '0' && line[*at + 1u] <= '9' && line[*at + 2u] >= '0' && line[*at + 2u] <= '9';
    if (ok)
    {
        const uint64_t fraction = (uint64_t)(line[*at + 1u] - '0') * 10u + (uint64_t)(line[*at + 2u] - '0');
        ok = whole <= (UINT64_MAX - fraction) / 100u;
        if (ok)
        {
            *value = whole * 100u + fraction;
            *at += 3u;
        }
    }
    return ok;
}

static bool valid_cell(const char* name, size_t length)
{
    const bool again = length >= 6u && memcmp(name + length - 6u, "-again", 6u) == 0;
    const size_t end = length - (again ? 6u : 0u);
    const char* dash = end > 2u ? memchr(name + 1u, '-', end - 1u) : NULL;
    const bool ok = length > 2u && name[0] == 'p' && dash != NULL && memchr(dash + 1u, '-', (size_t)(name + end - dash - 1u)) == NULL && listed(BUSTER_PADS, name + 1u, (size_t)(dash - name - 1)) && listed(BUSTER_CORPORA, dash + 1u, (size_t)(name + end - dash - 1));
    return ok;
}

static bool parse_line(const char* line, size_t length, bool too_long, FILE* output)
{
    bool ok = true;
    if (BUSTER_STARTS(line, length, "exclusive.sh: waiting for the 9700X, held by:"))
    {
        ok = fputs("wait\n", output) >= 0;
    }
    else if (!too_long && length == strlen(line) && strcmp(line, "sweep: finished") == 0)
    {
        ok = fputs("done\n", output) >= 0;
    }
    else if (!too_long && length == strlen(line) && strcmp(line, "sweep: stopped after three holds that failed") == 0)
    {
        ok = fputs("stop\n", output) >= 0;
    }
    else if (BUSTER_STARTS(line, length, "sweep: admitted"))
    {
        size_t at = 0u;
        uint64_t cs = 0u;
        ok = !too_long && take_literal(line, length, &at, "sweep: admitted after ") && take_seconds(line, length, &at, &cs) && take_literal(line, length, &at, " s in the sweep queue") && at == length;
        ok = ok && fprintf(output, "admit\t%" PRIu64 "\n", cs) > 0;
    }
    else if (BUSTER_STARTS(line, length, "sweep: held"))
    {
        size_t at = 0u;
        uint64_t held = 0u;
        uint64_t timing = 0u;
        uint64_t cells = 0u;
        uint64_t checking = 0u;
        uint64_t reading = 0u;
        size_t count = 0u;
        ok = !too_long && take_literal(line, length, &at, "sweep: held ") && take_seconds(line, length, &at, &held);
        ok = ok && take_literal(line, length, &at, " s: ") && take_seconds(line, length, &at, &timing);
        ok = ok && take_literal(line, length, &at, " s timing ") && take_digits(line, length, &at, UINT32_MAX, &count, &cells) && count != 0u;
        ok = ok && take_literal(line, length, &at, " cells, ") && take_seconds(line, length, &at, &checking);
        ok = ok && take_literal(line, length, &at, " s checking the files against the manifest, ") && take_seconds(line, length, &at, &reading);
        ok = ok && take_literal(line, length, &at, " s reading samples") && at == length;
        ok = ok && fprintf(output, "hold\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n", held, timing, cells, checking, reading) > 0;
    }
    else if (BUSTER_STARTS(line, length, "sweep: ") && !too_long && valid_cell(line + 7u, length - 7u))
    {
        ok = fprintf(output, "cell\t%.*s\n", (int)(length - 7u), line + 7u) > 0;
    }
    return ok;
}

static bool archive_parse(FILE* input, FILE* output)
{
    char line[BUSTER_LINE_BYTES];
    int status = 1;
    bool ok = true;
    while (ok && status == 1)
    {
        size_t length = 0u;
        bool too_long = false;
        status = read_line(input, line, sizeof(line), &length, &too_long);
        ok = status >= 0 && (status == 0 || parse_line(line, length, too_long, output));
    }
    return ok && status == 0 && ferror(input) == 0;
}

static bool self_test_case(const char* input, const char* expected, bool accepted)
{
    FILE* in = tmpfile();
    FILE* out = tmpfile();
    bool ok = in != NULL && out != NULL && fputs(input, in) >= 0 && fseek(in, 0, SEEK_SET) == 0 && archive_parse(in, out) == accepted;
    if (ok && accepted)
    {
        char text[256];
        const size_t count = fseek(out, 0, SEEK_SET) == 0 ? fread(text, 1u, sizeof(text) - 1u, out) : 0u;
        text[count] = '\0';
        ok = ferror(out) == 0 && strcmp(text, expected) == 0;
    }
    if (in != NULL)
    {
        fclose(in);
    }
    if (out != NULL)
    {
        fclose(out);
    }
    return ok;
}

static bool run_self_test(void)
{
    bool ok = self_test_case("noise\nexclusive.sh: waiting for the 9700X, held by: someone\nsweep: admitted after 0.29 s in the sweep queue\n"
                             "sweep: p528-shell\nsweep: p999-shell\nsweep: p0-headers-again\nsweep: p0-unknown\nsweep: held 1.15 s: 2.50 s timing 3 cells, 0.01 s checking the files against the manifest, 4.09 s reading samples\nsweep: finished\n",
                             "wait\nadmit\t29\ncell\tp528-shell\ncell\tp0-headers-again\nhold\t115\t250\t3\t1\t409\ndone\n", true);
    ok = self_test_case("sweep: stopped after three holds that failed\n", "stop\n", true) && ok;
    ok = self_test_case("sweep: finished", NULL, false) && ok;
    ok = self_test_case("sweep: p0-shell owner\nsweep: p0-shell-again-again\n", "", true) && ok;
    ok = self_test_case("sweep: admitted after 1.2 s in the sweep queue\n", NULL, false) && ok;
    ok = self_test_case("sweep: held 1.00 s: 2.00 s timing 3 cells, 0.00 s checking the files against the manifest,\n", NULL, false) && ok;
    ok = self_test_case("sweep: admitted after 999999999999999999999.99 s in the sweep queue\n", NULL, false) && ok;
    return ok;
}

int main(int argc, char** argv)
{
    const bool selftest = argc == 2 && strcmp(argv[1], "--self-test") == 0;
    bool ok = argc == 1 || selftest;
    if (selftest)
    {
        ok = run_self_test();
    }
    else if (ok)
    {
        ok = archive_parse(stdin, stdout);
        ok = fflush(stdout) == 0 && ok && ferror(stdout) == 0;
    }
    if (!ok)
    {
        fputs(argc == 1 || selftest ? "archive_log: failed\n" : "usage: archive_log [--self-test]\n", stderr);
    }
    return ok ? 0 : 1;
}
