// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// #5717. A four-run experiment with the engine's expander. No workers or shared engine state.
// Each input fits one tile, has no includes, and ends each text run on a semicolon.
#define BUSTER_WF_ENABLE_TRACE 0
#include <buster/compiler/c_wavefront.c>

#define BUSTER_RUNS 4u

typedef struct Version Version;
struct Version
{
    const char* name;
    unsigned start;
    unsigned end;
    const char* body;
};

// A missing row is the undefined binding. The last row restores the saved B.
static const Version versions[] = {
    { "B", 1, 2, "18" },
    { "CL", 2, 4, "19" },
    { "B", 3, 4, "18" },
};

static const char* const changes[BUSTER_RUNS] = {
    "",
    "#define B 18\n",
    "#pragma push_macro(\"B\")\n#undef B\n#define CL 19\n",
    "#pragma pop_macro(\"B\")\n",
};

static const char prelude[] =
    "#define A B\n"
    "#define CAT(a,b) a##b\n"
    "#define LOOP(t) LOOP(t)\n"
    "#define STR(t) #t\n"
    "#define USE(t) STR(t)\n";

static const char text[] = "A CAT(C,L) LOOP(A) USE(A) __LINE__ __FILE__;\n";

typedef struct Tokens Tokens;
struct Tokens
{
    char bytes[2048];
    size_t n;
};

static void check(bool valid)
{
    if (!valid)
    {
        fputs("clocks: check failed\n", stderr);
        exit(1);
    }
}

static void append(Tokens* out, const char* data, size_t n)
{
    check(n < sizeof(out->bytes) - out->n);
    memcpy(out->bytes + out->n, data, n);
    out->n += n;
    out->bytes[out->n] = '\0';
}

static WfEngine engine;

// Save kind and spelling. An identifier ID or a string offset has meaning only in its own engine.
static void expand(const char* source, Tokens* output)
{
    WfEngine* const e = &engine;
    check(wf_engine_init(e, BUSTER_WF_SLAB_BYTES));
    check(wf_load_source_buf_into_slab(e, "unit.c", (const uint8_t*)source, strlen(source)));
    wf_prepare_unit_cold(e);
    while (e->lex_pos < e->cur_src_end)
    {
        const uint64_t before = e->lex_pos;
        const uint32_t n = wf_lex_tile(e, 0u, 4096u);
        check(!e->failed && e->lex_pos > before && n < 4096u);
        if (n != 0u)
        {
            wf_intern_tile(e, 0u);
            const uint32_t count = wf_pp_expand_tile(e, 0u, e->lex_pos >= e->cur_src_end);
            check(!e->failed && !e->pp_deferred_macro && e->pp_spill_head == e->pp_spill_tail);
            for (uint32_t i = 0u; i < count; ++i)
            {
                const WfPpTok t = { .kind = e->tile->kind[i], .data = e->tile->data[i] };
                char spelling[128];
                const uint32_t length = wf_pp_spell_tok_cold(e, &t, (uint8_t*)spelling, sizeof(spelling));
                check(length > 0u && length < sizeof(spelling));
                char prefix[32];
                const int size = snprintf(prefix, sizeof(prefix), "%u/%u:", t.kind, length);
                check(size > 0 && (size_t)size < sizeof(prefix));
                append(output, prefix, (size_t)size);
                append(output, spelling, length);
                append(output, " ", 1u);
            }
            e->tile->dyn_line_count = 0u;
        }
    }
    wf_engine_destroy(e);
}

static void run_text(Tokens* source, unsigned i)
{
    char location[64];
    const int n = snprintf(location, sizeof(location), "#line %u \"part%u.c\"\n", 10u * (i + 1u), i);
    check(n > 0 && (size_t)n < sizeof(location));
    append(source, location, (size_t)n);
    append(source, text, strlen(text));
}

static bool compare(const unsigned* order, const Tokens* serial, bool final_table)
{
    Tokens outputs[BUSTER_RUNS] = {0};
    for (unsigned j = 0; j < BUSTER_RUNS; ++j)
    {
        const unsigned i = order[j];
        const unsigned clock = final_table ? BUSTER_RUNS - 1u : i;
        Tokens source = {0};
        append(&source, prelude, strlen(prelude));
        for (size_t k = 0; k < sizeof(versions) / sizeof(versions[0]); ++k)
        {
            const Version* const v = &versions[k];
            if (v->start <= clock && clock < v->end)
            {
                char line[128];
                const int n = snprintf(line, sizeof(line), "#define %s %s\n", v->name, v->body);
                check(n > 0 && (size_t)n < sizeof(line));
                append(&source, line, (size_t)n);
            }
        }
        run_text(&source, i);
        expand(source.bytes, &outputs[i]);
    }
    Tokens joined = {0};
    for (unsigned i = 0; i < BUSTER_RUNS; ++i)
    {
        append(&joined, outputs[i].bytes, outputs[i].n);
    }
    const bool match = serial->n == joined.n && memcmp(serial->bytes, joined.bytes, serial->n) == 0;
    if (match == final_table)
    {
        fprintf(stderr, "unexpected result: %s\n", joined.bytes);
    }
    return match;
}

static unsigned schedules(unsigned* order, unsigned used, unsigned next, const Tokens* serial)
{
    unsigned tested = 0;
    if (next == BUSTER_RUNS)
    {
        check(compare(order, serial, false));
        tested = 1u;
    }
    else
    {
        for (unsigned i = 0; i < BUSTER_RUNS; ++i)
        {
            if ((used & (1u << i)) == 0u)
            {
                order[next] = i;
                tested += schedules(order, used | (1u << i), next + 1u, serial);
            }
        }
    }
    return tested;
}

int main(void)
{
    Tokens unit = {0};
    append(&unit, prelude, strlen(prelude));
    for (unsigned i = 0; i < BUSTER_RUNS; ++i)
    {
        append(&unit, changes[i], strlen(changes[i]));
        run_text(&unit, i);
    }
    Tokens serial = {0};
    expand(unit.bytes, &serial);
    printf("serial: %s\n", serial.bytes);
    unsigned order[BUSTER_RUNS] = {0};
    const unsigned tested = schedules(order, 0u, 0u, &serial);
    check(tested == 24u);
    check(!compare(order, &serial, true));
    printf("clocked runs: %u/%u schedules equal serial, final table differs\n", tested, tested);
    return 0;
}
