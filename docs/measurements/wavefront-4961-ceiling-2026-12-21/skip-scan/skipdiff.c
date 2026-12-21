// Differential fuzz of the skipped-group scanner: the version on main against the rewrite, on random text.
// usage: skipdiff SEED CASES
#include <buster/compiler/c_wavefront.c>
#define wf_warp_inactive_if wf_warp_inactive_if_old
#include "skip_old.c"
#undef wf_warp_inactive_if

static uint64_t rs;
static uint32_t rnd(uint32_t n)
{
    rs ^= rs << 13;
    rs ^= rs >> 7;
    rs ^= rs << 17;
    return (uint32_t)((rs >> 20) % n);
}

static const char* const frag[] = {
    "/\\\n*", "*\\\n/", "/\\\r\n*", "*\\\r\n/", "/\\\n\\\n*",
    "/*", "*/", "/*", "*/", "//", "\"", "'", "\\", "\\\n", "\\\r\n", "\n", "\n", "\n", "\n", " ", "  ", "\t", "\r\n", "/", "*", "/**/", "/***/", "/*/", "*/*", "a", "word", "x = y;",
    "don't", "\"a/*b\"", "'\"'", "'\\''", "\"\\\"\"", "\v", "\f", "%", "%d",
    "#if 0\n", "#if 1\n", "#ifdef A\n", "#ifndef B\n", "#else\n", "#elif 0\n", "#elif 1\n", "#endif\n", "#endif\n", "#define X 1\n", "#include <a>\n", "#error it's bad\n",
    "\n#if 0\n", "\n#ifdef A\n", "\n#ifndef B\n", "\n#else\n", "\n#elif 0\n", "\n#elif 1\n", "\n#endif\n", "\n#endif\n", "\n  #  endif\n", "\n # if x\n", "\n%:endif\n", "\n%: if 0\n", "\n#/**/endif\n",
    "\n#\\\nendif\n", "\n#en\\\ndif\n", "\n#endifx\n", "\n#iffy\n", "\n#elsewhere\n", "\n#else/* c */\n", "\n#endif // x\n", "\n#endif /* x\n", "#", "##", "#x", "\n#", "\n/* c */ #endif\n", "\n* text\n", " ** text **\n",
    "................................................................", "int f(void) { return 0; }\n",
};

// The reference: phase 2 first (splices out, with a map back), then phase 3 and the directives of a skipped group.
// Returns the position after the line of the directive that ends the skip, UINT64_MAX when the group is not closed.
static uint64_t oracle(const uint8_t* s, uint64_t start, uint64_t n, uint32_t mode, uint32_t* what)
{
    static uint8_t t[1u << 16];
    static uint32_t m[1u << 16];
    uint32_t k = 0u;
    for (uint64_t i = start; i < n;)
    {
        if (s[i] == '\\' && s[i + 1u] == '\n') { i += 2u; continue; }
        if (s[i] == '\\' && s[i + 1u] == '\r' && s[i + 2u] == '\n') { i += 3u; continue; }
        t[k] = s[i];
        m[k++] = (uint32_t)i;
        i += 1u;
    }
    memset(t + k, 0, 16u);
    m[k] = (uint32_t)n;
    uint32_t nest = 0u;
    uint64_t seen = mode == 's' ? 1u : 0u;
    // The text starts at a line start, or behind a directive's name.
    bool first = start == 0u || s[start - 1u] == '\n';
    *what = 0u;
    for (uint32_t i = 0u; i < k;)
    {
        const uint8_t c = t[i];
        if (c == '\n') { first = true; i += 1u; }
        else if (c == ' ' || c == '\t' || c == '\v' || c == '\f' || c == '\r') { i += 1u; }
        else if (c == '/' && t[i + 1u] == '*')
        {
            i += 2u;
            while (i < k && !(t[i] == '*' && t[i + 1u] == '/')) { i += 1u; }
            i += 2u;
        }
        else if (c == '/' && t[i + 1u] == '/') { while (i < k && t[i] != '\n') { i += 1u; } }
        else if (c == '"' || c == '\'')
        {
            first = false;
            i += 1u;
            while (i < k && t[i] != '\n' && t[i] != c) { i += t[i] == '\\' && t[i + 1u] != '\n' ? 2u : 1u; }
            i += (uint32_t)(i < k && t[i] == c);
        }
        else if (first && (c == '#' || (c == '%' && t[i + 1u] == ':')))
        {
            first = false;
            i += c == '#' ? 1u : 2u;
            for (bool more = true; more && i < k;)
            {
                more = false;
                while (t[i] == ' ' || t[i] == '\t' || t[i] == '\v' || t[i] == '\f') { i += 1u; more = true; }
                if (t[i] == '/' && t[i + 1u] == '*')
                {
                    i += 2u;
                    while (i < k && !(t[i] == '*' && t[i + 1u] == '/')) { i += 1u; }
                    i += 2u;
                    more = true;
                }
            }
            uint32_t l = 0u;
            while (i + l < k && wf_ident_char_lut[t[i + l]]) { l += 1u; }
            const uint8_t* const w = t + i;
            const uint32_t d = l == 2u && memcmp(w, "if", 2u) == 0 ? 1u : l == 5u && memcmp(w, "ifdef", 5u) == 0 ? 1u : l == 6u && memcmp(w, "ifndef", 6u) == 0 ? 1u
                             : l == 5u && memcmp(w, "endif", 5u) == 0 ? 2u : l == 4u && memcmp(w, "else", 4u) == 0 ? 3u : l == 4u && memcmp(w, "elif", 4u) == 0 ? 4u : 0u;
            i += l;
            bool stop = false;
            if (d == 1u) { nest += 1u; seen &= ~(UINT64_C(1) << nest); }
            if (d == 2u) { stop = nest == 0u; nest -= (uint32_t)(nest != 0u); }
            if (d == 3u || d == 4u)
            {
                if (nest == 0u && mode == 1u)
                {
                    while (t[i] == ' ') { i += 1u; }
                    stop = d == 3u || t[i] == '1';
                }
                else
                {
                    if (((seen >> nest) & 1u) != 0u) { *what = 9u; return UINT64_MAX; }
                    seen |= d == 3u ? UINT64_C(1) << nest : 0u;
                }
            }
            if (stop)
            {
                *what = d;
                // The rest of the line, comments and quotes read.
                while (i < k && t[i] != '\n')
                {
                    if (t[i] == '/' && t[i + 1u] == '*')
                    {
                        i += 2u;
                        while (i < k && !(t[i] == '*' && t[i + 1u] == '/')) { i += 1u; }
                        i += 2u;
                    }
                    else if (t[i] == '/' && t[i + 1u] == '/') { while (i < k && t[i] != '\n') { i += 1u; } }
                    else if (t[i] == '"' || t[i] == '\'')
                    {
                        const uint8_t e = t[i++];
                        while (i < k && t[i] != '\n' && t[i] != e) { i += t[i] == '\\' && t[i + 1u] != '\n' ? 2u : 1u; }
                        i += (uint32_t)(i < k && t[i] == e);
                    }
                    else { i += 1u; }
                }
                return i < k ? (uint64_t)m[i] + 1u : n;
            }
        }
        else { first = false; i += 1u; }
    }
    return UINT64_MAX;
}

int main(int argc, char** argv)
{
    uint64_t both = 0u;
    uint64_t differ = 0u;
    uint64_t better = 0u;
    uint64_t worse = 0u;
    uint64_t neither = 0u;
    rs = strtoull(argv[1], NULL, 10) * 0x9E3779B97F4A7C15u + 88172645463325252u;
    const uint64_t cases = strtoull(argv[2], NULL, 10);
    (void)argc;
    WfEngine* const e = mmap(NULL, sizeof(WfEngine), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    uint8_t* const a = calloc(1u, 1u << 16);
    uint8_t* const b = calloc(1u, 1u << 16);
    uint64_t closed = 0u;
    uint64_t bytes = 0u;
    for (uint64_t c = 0u; c < cases; c += 1u)
    {
        uint32_t n = 8u;
        memcpy(a, "#if 0\n\n\n", 8u);
        const uint32_t parts = 1u + rnd(c % 4u == 0u ? 60u : 14u);
        for (uint32_t i = 0u; i < parts; i += 1u)
        {
            const char* const f = frag[rnd((uint32_t)(sizeof(frag) / sizeof(frag[0])))];
            const uint32_t l = (uint32_t)strlen(f);
            memcpy(a + n, f, l);
            n += l;
        }
        memset(a + n, 0, 320u);
        memcpy(b, a, (size_t)n + 320u);
        const uint32_t mode = rnd(3u) == 0u ? (rnd(2u) != 0u ? 's' : 'i') : 1u;
        const uint64_t start = 6u + rnd(3u);
        uint64_t r[2];
        uint64_t st[2][6];
        const char* why[2];
        for (uint32_t k = 0u; k < 2u; k += 1u)
        {
            e->src = k == 0u ? a : b;
            e->src_len = n;
            e->cur_src_end = n;
            e->failed = false;
            e->fail_reason = NULL;
            e->pp_if_depth = 1u;
            memset(e->pp_if_stack, 1, 8u);
            e->pp_skip_else = 0u;
            e->inc_depth = 0u;
            e->pp_elif_resume = false;
            e->lex_stopped_at_dir = false;
            r[k] = k == 0u ? wf_warp_inactive_if_old(e, start, n, mode) : wf_warp_inactive_if(e, start, n, mode);
            st[k][0] = e->pp_if_depth;
            st[k][1] = 0u;
            memcpy(&st[k][1], e->pp_if_stack, 8u);
            st[k][2] = e->failed;
            st[k][3] = 0u;
            st[k][4] = e->pp_elif_resume;
            st[k][5] = e->lex_stopped_at_dir;
            why[k] = e->fail_reason;
        }
        closed += st[0][2] == 0u;
        bytes += n;
        const bool same = r[0] == r[1] && memcmp(st[0], st[1], sizeof(st[0])) == 0 && memcmp(a, b, n) == 0;
        uint32_t what = 0u;
        const uint64_t want = oracle(b, start, n, mode, &what);
        const bool okn = want == UINT64_MAX ? st[1][2] != 0u : (st[1][2] == 0u && r[1] == want);
        const bool oko = want == UINT64_MAX ? st[0][2] != 0u : (st[0][2] == 0u && r[0] == want);
        both += okn && oko;
        better += okn && !oko;
        worse += !okn && oko;
        neither += !okn && !oko;
        if (!okn && oko && worse <= 3u)
        {
            printf("case %llu mode %u start %llu: want %lld (%u); old %llu failed %llu (%s), new %llu failed %llu (%s)\n", (unsigned long long)c, mode, (unsigned long long)start, (long long)want, what, (unsigned long long)r[0],
                   (unsigned long long)st[0][2], why[0] != NULL ? why[0] : "", (unsigned long long)r[1], (unsigned long long)st[1][2], why[1] != NULL ? why[1] : "");
            for (uint32_t i = 0u; i < n; i += 1u)
            {
                if (b[i] == '\n') { printf("\\n\n"); } else if (b[i] < 32u) { printf("\\x%02x", b[i]); } else { putchar(b[i]); }
            }
            printf("\n");
        }
        differ += !same;
    }
    printf("seed %s: %llu cases, %llu bytes, %llu closed; old and new differ on %llu; against the reference: both right %llu, only new %llu, only old %llu, neither %llu\n", argv[1], (unsigned long long)cases,
           (unsigned long long)bytes, (unsigned long long)closed, (unsigned long long)differ, (unsigned long long)both, (unsigned long long)better, (unsigned long long)worse, (unsigned long long)neither);
    return 0;
}
