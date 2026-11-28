// Development tool: random C-like texts through two fronts (front_base, front_head: front_wrap.c over each tree's
// c_direct_lex.c), their token streams compared; the head front also against itself with small scan steps.
//   frontfuzz --seed S --cases N [--pieces M] [--dir INCLUDE_DIR] [--only K] [--keep-going] [--verbose]
// A text sits at the end of a mapping with an unreadable page after it: a read past the text faults.
#define _GNU_SOURCE
#include <setjmp.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

uint32_t front_base(const char* text, uint64_t length, uint32_t step, uint32_t flags, const char* include_dir, uint8_t* kinds, uint64_t* canon, uint32_t capacity,
                    const char** bail);
uint32_t front_head(const char* text, uint64_t length, uint32_t step, uint32_t flags, const char* include_dir, uint8_t* kinds, uint64_t* canon, uint32_t capacity,
                    const char** bail);

enum { TEXT_MAX = 1 << 21, TOKENS_MAX = 1 << 20 };
uint32_t front_bail_line;

static uint64_t rng_state;
static uint64_t rng(void)
{
    uint64_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    rng_state = x;
    return x * UINT64_C(0x2545f4914f6cdd1d);
}
static uint32_t below(uint32_t n) { return n == 0 ? 0 : (uint32_t)((rng() >> 11) % n); }
static bool chance(uint32_t percent) { return below(100) < percent; }

static char* text;
static uint64_t length;
static uint32_t tokens_on_line;
static void put(const char* s, uint64_t n)
{
    if (length + n < TEXT_MAX - 4096)
    {
        memcpy(text + length, s, n);
        length += n;
        if (memchr(s, '\n', n) != NULL) { tokens_on_line = 0; }
    }
}
static void puts_(const char* s) { put(s, strlen(s)); }
static void putc_(char c) { put(&c, 1); }

static const char* const keywords[] = { "int", "for", "while", "return", "if", "else", "struct", "sizeof", "char", "void", "static", "const", "do", "unsigned", "long",
                                        "typedef", "switch", "case", "break", "goto", "double", "float", "enum", "union", "extern", "inline", "_Bool", "short",
                                        "__attribute__", "__extension__", "asm", "typeof", "__typeof__", "restrict", "volatile", "default", "continue", "signed" };
static const char* const builtins[] = { "__LINE__", "__FILE__", "__COUNTER__", "__func__", "__DATE__x", "defined", "__VA_ARGS__x", "__STDC_x", "NULL", "__LINE__" };

// Macros the text has defined so far: 0 none, 1 object, 2 function of n params.
enum { MACROS = 24 };
static uint8_t macro_kind[MACROS];
static uint8_t macro_params[MACROS];
static bool macro_variadic[MACROS];
static bool in_directive;
static bool in_args;
static uint32_t if_depth;
static uint32_t skip_depth;   // the depth of the group the text is skipped in, or 0
static uint64_t else_seen;    // a bit a depth: the group has had its #else
static bool c23;
static bool padded;
static uint32_t wildness;     // how often, in percent, a construct the direct path may refuse is allowed

// Whether a construct that may be invalid C, or that the direct path leaves for, is allowed here: always in a skipped
// group, whose text no front lexes.
static bool odd(void) { return below(100) < (skip_depth != 0 && wildness < 6 ? 6 : wildness); }

static void macro_name(uint32_t i)
{
    char name[40];
    static const char* const shapes[] = { "M%u", "MACRO_%u", "A_MACRO_OF_SOME_LENGTH_%u", "m%u_" };
    const int n = snprintf(name, sizeof(name), shapes[i % 4u], i);
    put(name, (uint64_t)n);
}

static void ident(void)
{
    const uint32_t r = below(100);
    if (r < 22)
    {
        puts_(keywords[below(sizeof(keywords) / sizeof(keywords[0]))]);
    }
    else if (r < 27)
    {
        puts_(builtins[below(sizeof(builtins) / sizeof(builtins[0]))]);
    }
    else if (r < 45)
    {
        // A macro's name: a function's without its call is the name itself, and with a call it must be well-formed.
        const uint32_t m = below(MACROS);
        macro_name(m);
    }
    else
    {
        // A name of a length that meets the lookup's three ways, from a small alphabet so that names repeat.
        static const uint32_t lengths[] = { 1, 1, 2, 3, 4, 5, 6, 7, 8, 8, 9, 10, 12, 15, 16, 16, 17, 18, 24, 31, 32, 33, 40, 63, 64, 65, 100, 254, 255, 256, 257, 300 };
        uint32_t len = lengths[below(chance(3) ? 32 : 24)];
        if (chance(1) && chance(10)) { len = 1000 + below(70000); }
        char first = (char)("abcxyzABC_"[below(10)]);
        putc_(first);
        const uint32_t variety = 1 + below(3);
        for (uint32_t i = 1; i < len; i += 1)
        {
            putc_((char)("ab01_Zz9"[(i * 7u + below(variety)) % 8u]));
        }
    }
}

static void number(void)
{
    const uint32_t r = below(100);
    char buf[64];
    int n = 0;
    bool integer = true;
    if (r < 40) { n = snprintf(buf, sizeof(buf), "%u", below(chance(50) ? 10 : chance(50) ? 100000 : 0x7fffffffu)); }
    else if (r < 44) { n = snprintf(buf, sizeof(buf), "%u", 0x7ffffff0u + below(64)); }
    else if (r < 48) { n = snprintf(buf, sizeof(buf), "%llu", (unsigned long long)(rng() >> (odd() ? 0 : 1 + below(40)))); }
    else if (r < 62) { n = snprintf(buf, sizeof(buf), chance(50) ? "0x%x" : "0X%X", below(chance(50) ? 256 : 0xffffffffu)); }
    else if (r < 67) { n = snprintf(buf, sizeof(buf), "0x%llx", (unsigned long long)rng() >> below(40)); }
    else if (r < 72) { n = snprintf(buf, sizeof(buf), "0%o", below(100000)); }
    else if (r < 75) { n = snprintf(buf, sizeof(buf), "0b%u", below(2) * 1001u + below(2) * 110u); }
    else if (r < 80) { n = snprintf(buf, sizeof(buf), "%u.%u", below(1000), below(1000)); integer = false; }
    else if (r < 83) { n = snprintf(buf, sizeof(buf), ".%u", below(1000)); integer = false; }
    else if (r < 87) { n = snprintf(buf, sizeof(buf), "%ue%s%u", below(100), chance(50) ? "+" : chance(50) ? "-" : "", below(30)); integer = false; }
    else if (r < 89) { n = snprintf(buf, sizeof(buf), "0x%xp%s%u", below(100), chance(50) ? "+" : "-", below(30)); integer = false; }
    else if (r < 91) { n = snprintf(buf, sizeof(buf), "%u.", below(100)); integer = false; }
    else if (r < 93) { n = odd() ? snprintf(buf, sizeof(buf), "%u'%03u", below(100), below(1000)) : snprintf(buf, sizeof(buf), "%u", below(1000)); }
    else if (r < 95) { n = snprintf(buf, sizeof(buf), odd() ? "0%u" : "%u", 8 + below(2)); }
    else if (r < 97) { n = snprintf(buf, sizeof(buf), "%u%s", below(100), !odd() ? "" : chance(50) ? "ex" : "_q"); }
    else if (r < 98) { n = snprintf(buf, sizeof(buf), "00000000%u", below(8)); }
    else { n = snprintf(buf, sizeof(buf), odd() ? "0x" : "0x0"); }
    put(buf, (uint64_t)n);
    if (chance(18))
    {
        static const char* const int_suffixes[] = { "u", "U", "l", "L", "ul", "UL", "ll", "LL", "ull", "llu", "lu", "uLL" };
        static const char* const float_suffixes[] = { "f", "F", "l", "L" };
        static const char* const odd_suffixes[] = { "i", "wb", "z", "f", "lul", "lL", "uu" };
        if (odd()) { puts_(odd_suffixes[below(7)]); }
        else if (integer) { puts_(int_suffixes[below(12)]); }
        else { puts_(float_suffixes[below(4)]); }
    }
}

static void literal_body(char quote, uint32_t max)
{
    const uint32_t len = chance(2) ? below(max * 40u) : below(max);
    for (uint32_t i = 0; i < len; i += 1)
    {
        const uint32_t r = below(1000);
        if (r < 30)
        {
            static const char* const escapes[] = { "\\n", "\\t", "\\\\", "\\\"", "\\'", "\\0", "\\x41", "\\101", "\\a", "\\r", "\\7", "\\x7f", "\\e", "\\?" };
            const uint32_t e = below(odd() ? 14 : 12);
            puts_(escapes[e]);
            // (A numeric escape takes the digits after it: past a byte's value is the full pipeline's error.)
            if ((e == 5 || e == 6 || e == 7 || e == 10 || e == 11) && !odd()) { putc_((char)("ghk_ ;"[below(6)])); }
        }
        else if (r < 33) { if (below(100) < wildness) { puts_("\\u00e9"); } }
        else if (r < 36 && !in_directive) { puts_(!odd() ? "\\\n" : chance(60) ? "\\\r\n" : "\\ \n"); }
        else if (r < 60) { puts_(chance(50) ? "/*" : chance(50) ? "//" : "*/"); }
        else if (r < 70) { putc_(quote == '"' ? '\'' : '"'); }
        else if (r < 80) { putc_('#'); }
        else if (r < 82) { putc_(odd() ? (char)(0x80 + below(0x80)) : 'e'); }
        else if (r < 84) { if (odd() && !in_directive) { putc_('\n'); } }
        else if (r < 86) { if (odd()) { putc_('\\'); } }
        else if (r < 88) { if (odd()) { putc_(quote); } }
        else { putc_((char)(" abcdefghijklmnopqrstuvwxyz0123456789_+-*/%(){}[];,.<>=!&|^~?:@$`"[below(63)])); }
    }
}

static void string(void)
{
    if (chance(6)) { puts_(odd() ? (chance(40) ? "L" : chance(50) ? "u" : "U") : "u8"); }
    else if (chance(1) && odd()) { puts_("R\"x(raw)x"); }
    putc_('"');
    literal_body('"', 30);
    putc_('"');
}

static void character(void)
{
    if (chance(6) && odd()) { puts_(chance(50) ? "L" : chance(50) ? "u" : "u8"); }
    putc_('\'');
    const uint32_t r = below(100);
    if (r < 70 || !odd())
    {
        if (chance(80)) { putc_((char)("abcxyz019 +#\"/*"[below(15)])); }
        else { static const char* const e[] = { "\\n", "\\'", "\\\\", "\\0", "\\x41", "\\101", "\\\"" }; puts_(e[below(7)]); }
    }
    else if (r < 92) { puts_("ab"); }
    else if (r < 97) { literal_body('\'', 6); }
    putc_('\'');
}

static void punct(void)
{
    static const char* const all[] = { "{", "}", "[", "]", ";", ".", "->", "...", "?", ":", "~", "!", "++", "--", "+", "-", "*", "/", "%", "&", "|",
                                       "^", "<<", ">>", "<", "<=", ">", ">=", "==", "!=", "&&", "||", "=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=",
                                       ">>=", "(", ")", ",", "#", "##", "..", "<:", ":>", "<%", "%>", "%:", "@", "$", "`", "\\", "::" };
    // 43 plain ones; then the parentheses and the comma, which a call's arguments count; then '#' and "##", which a
    // macro's body can't hold anywhere; then the ones the direct path may refuse.
    uint32_t i = below(43);
    if (!in_args && chance(22)) { i = 43 + below(3); }
    else if (chance(3) && (in_directive ? odd() : tokens_on_line != 0 || odd())) { i = 46 + below(2); }
    else if (chance(4) && odd()) { i = 48 + below(11); }
    puts_(all[i]);
}

static void space(void)
{
    const uint32_t r = below(1000);
    if (r < 560) { putc_(' '); }
    else if (r < 600) { puts_("  "); }
    else if (r < 640) { putc_('\t'); }
    else if (in_directive)
    {
        if (r < 660) { puts_(odd() ? "\\\n" : " \\\n "); }
        else if (r < 664) { puts_(odd() ? "\\\r\n" : " \\\r\n "); }
        else if (r < 668 && odd()) { puts_("\\ \n"); }
        else { putc_(' '); }
    }
    else if (r < 900) { putc_('\n'); }
    else if (r < 930) { puts_("\n\n"); }
    else if (r < 950) { puts_("\n    "); }
    else if (r < 960) { puts_("\r\n"); }
    else if (r < 966) { putc_('\f'); }
    else if (r < 972) { putc_('\v'); }
    else if (r < 984) { puts_(odd() ? "\\\n" : " \\\n "); }
    else if (r < 988) { puts_(odd() ? "\\\r\n" : " \\\r\n "); }
    else if (r < 991) { puts_(odd() ? "\\ \n" : " "); }
    else if (r < 994) { putc_(odd() ? '\r' : ' '); }
    else { for (uint32_t i = below(200); i != 0; i -= 1) { putc_(chance(90) ? ' ' : in_directive ? ' ' : '\n'); } }
}

static void comment(void)
{
    if (chance(in_directive ? 90 : 60))
    {
        puts_("/*");
        uint32_t len = chance(4) ? below(6000) : below(60);
        if (chance(1) && chance(20)) { len = 20000 + below(120000); }
        for (uint32_t i = 0; i < len; i += 1)
        {
            const uint32_t r = below(1000);
            if (r < 40 && !in_directive) { putc_('\n'); }
            else if (r < 60) { putc_('*'); if (chance(80)) { putc_(' '); } }
            else if (r < 80) { if (text[length - 1] != '*' || odd()) { putc_('/'); } }
            else if (r < 90) { putc_('"'); }
            else if (r < 100) { putc_('\''); }
            else if (r < 110) { putc_('\\'); }
            else if (r < 118 && !in_directive) { puts_("\n#endif"); }
            else if (r < 122) { if (text[length - 1] != '*' || odd()) { puts_("/ *"); } }
            else if (r < 126) { if (text[length - 1] != '*' || odd()) { puts_("//"); } }
            else if (r < 128) { putc_((char)(0x80 + below(0x80))); }
            else { putc_((char)(" abcdefghij klmnop qrstuvwxyz0123456789_"[below(40)])); }
        }
        // (A '*' right before a '/' in the text above ends the comment early: what follows is lexed, and may be anything.)
        if (chance(3)) { putc_('*'); }
        if (chance(2) && (text[length - 1] != '*' || odd())) { putc_('/'); }
        puts_("*/");
    }
    else
    {
        puts_("//");
        const uint32_t len = chance(4) ? below(600) : below(50);
        for (uint32_t i = 0; i < len; i += 1)
        {
            const uint32_t r = below(1000);
            if (r < 20) { puts_("/*"); }
            else if (r < 40) { puts_("*/"); }
            else if (r < 60) { putc_('"'); }
            else if (r < 80) { putc_('\''); }
            else if (r < 90) { putc_('\\'); putc_(' '); }
            else if (r < 95) { putc_('#'); }
            else { putc_((char)(" abcdefghij klmnop qrstuvwxyz0123456789_"[below(40)])); }
        }
        if (chance(4)) { puts_(chance(70) ? "\\\n#endif more" : !odd() ? "\\\n" : chance(50) ? "\\\r\n more" : "\\ \n more"); }
        if (!in_directive) { putc_('\n'); }
    }
}

static void token(uint32_t depth);

static void call(uint32_t depth)
{
    // A function-like macro's call with its parameters' count, unless oddness is allowed.
    uint32_t m = below(MACROS);
    for (uint32_t tries = 0; tries < 8 && macro_kind[m] != 2 && !odd(); tries += 1) { m = below(MACROS); }
    const bool was_in_args = in_args;
    macro_name(m);
    if (chance(15)) { space(); }
    if (chance(4)) { comment(); if (in_directive && text[length - 1] == '\n') { length -= 1; } }
    putc_('(');
    in_args = true;
    uint32_t args = odd() && chance(25) ? below(4) : macro_params[m];
    if (macro_variadic[m] && chance(60)) { args += below(3); }
    for (uint32_t a = 0; a < args; a += 1)
    {
        if (a != 0) { putc_(','); }
        const uint32_t n = chance(8) && (args != 1 || odd()) ? 0 : 1 + below(4);
        for (uint32_t i = 0; i < n; i += 1)
        {
            if (chance(30) || !odd()) { space(); }
            if (depth < 3 && chance(12)) { putc_('('); token(depth + 1); if (chance(30)) { putc_(','); token(depth + 1); } putc_(')'); }
            else { token(depth + 1); }
        }
    }
    in_args = was_in_args;
    if (chance(97) || !odd()) { putc_(')'); }
}

static void token(uint32_t depth)
{
    const uint32_t r = below(1000);
    const uint64_t before = length;
    if (r < 380) { ident(); }
    else if (r < 520) { number(); }
    else if (r < 800) { punct(); }
    else if (r < 860) { string(); }
    else if (r < 890) { character(); }
    else if (r < 930 && depth < 3) { call(depth); }
    else if (r < 960) { if (!in_directive || chance(50)) { comment(); if (in_directive && text[length - 1] == '\n') { length -= 1; } } }
    else { ident(); if (c23 && !odd()) { putc_(' '); } if (chance(50)) { string(); } else { character(); } }
    if (!(r >= 930 && r < 960) && length != before && text[length - 1] != '\n') { tokens_on_line += 1; }
}

static void run(uint32_t n)
{
    for (uint32_t i = 0; i < n; i += 1)
    {
        token(0);
        // (Two tokens with nothing between them may be one token: a number and a name, two punctuators.)
        if (chance(72) || !odd()) { space(); }
    }
}

static void line_start(void)
{
    if (length != 0 && text[length - 1] != '\n') { putc_('\n'); }
    // A splice at the last line's end would join this line to it: an empty line takes the splice.
    uint64_t q = length;
    while (q != 0 && (text[q - 1] == '\n' || text[q - 1] == '\r' || text[q - 1] == ' ' || text[q - 1] == '\t' || text[q - 1] == '\f' || text[q - 1] == '\v')) { q -= 1; }
    if (q != 0 && text[q - 1] == '\\' && !odd()) { putc_('\n'); }
    if (chance(15)) { puts_(chance(50) ? "  " : chance(50) ? "\t" : " /* c */ "); }
    if (chance(1) && odd()) { puts_("\\\n"); }
}

static void directive(void)
{
    const uint32_t r = below(1000);
    const uint32_t m = below(MACROS);
    // (Defined again another way, which the full pipeline warns of: undefined first unless oddness is allowed.)
    if (r < 330 && macro_kind[m] != 0 && !odd())
    {
        line_start();
        puts_("#undef ");
        macro_name(m);
        putc_('\n');
    }
    line_start();
    putc_('#');
    if (chance(12)) { puts_(chance(50) ? " " : chance(50) || !odd() ? "  \t" : "/**/"); }
    in_directive = true;
    if (r < 330)
    {
        puts_("define ");
        macro_name(m);
        const uint32_t shape = below(100);
        macro_variadic[m] = false;
        macro_params[m] = 0;
        if (shape < 12) { macro_kind[m] = 1; }
        else if (shape < 30) { macro_kind[m] = 1; putc_(' '); number(); }
        else if (shape < 40) { macro_kind[m] = 1; putc_(' '); ident(); }
        else if (shape < 47) { macro_kind[m] = 1; putc_(' '); string(); }
        else if (shape < 60) { macro_kind[m] = 1; putc_(' '); run(1 + below(6)); }
        else if (shape < 70) { macro_kind[m] = 2; macro_params[m] = 1; puts_("(x) (x)"); }
        else if (shape < 78) { macro_kind[m] = 2; macro_params[m] = 1; puts_("(x) x"); }
        else if (shape < 84) { macro_kind[m] = 2; macro_params[m] = 0; puts_("() "); run(below(4)); }
        else if (shape < 90) { macro_kind[m] = 2; macro_params[m] = 2; puts_(chance(80) ? "(a, b) a + b" : chance(50) ? "(a,b) a ## b" : "(a, b) #a b"); }
        else if (shape < 94) { macro_kind[m] = 2; macro_params[m] = 1; puts_(chance(50) && padded ? "(x) ((void)0)" : "(x)"); }
        else if (shape < 97) { macro_kind[m] = 2; macro_params[m] = 1; macro_variadic[m] = true; puts_("(a, ...) a __VA_ARGS__"); }
        else { macro_kind[m] = 2; macro_params[m] = 1; puts_("(x) "); run(1 + below(5)); puts_(" x"); }
    }
    else if (r < 370) { puts_("undef "); macro_name(m); macro_kind[m] = 0; }
    else if (r < 470)
    {
        const bool skipped = chance(80);
        puts_(skipped ? "if 0" : "if 1");
        if_depth += 1;
        else_seen &= ~(UINT64_C(1) << (if_depth & 63u));
        if (skipped && skip_depth == 0) { skip_depth = if_depth; }
    }
    else if (r < 520) { puts_(chance(50) ? "ifdef " : "ifndef "); macro_name(below(MACROS)); if_depth += 1; else_seen &= ~(UINT64_C(1) << (if_depth & 63u)); }
    else if (r < 545)
    {
        puts_("if ");
        if (chance(50)) { puts_("defined("); macro_name(below(MACROS)); puts_(")"); }
        else { char buf[32]; put(buf, (uint64_t)snprintf(buf, sizeof(buf), "%u", below(8))); puts_(chance(50) ? " > 3" : " == 0 || 1"); }
        if_depth += 1;
        else_seen &= ~(UINT64_C(1) << (if_depth & 63u));
    }
    else if (r < 610 && if_depth != 0 && if_depth < 60 && ((else_seen >> (if_depth & 63u)) & 1u) == 0)
    {
        // (An #else or #elif of the group the text is skipped in may make its text live again: no more oddness.)
        const bool is_else = chance(60);
        puts_(is_else ? "else" : chance(50) ? "elif 1" : "elif 0");
        if (is_else) { else_seen |= UINT64_C(1) << (if_depth & 63u); }
        if (skip_depth == if_depth) { skip_depth = 0; }
    }
    else if (r < 760 && if_depth != 0)
    {
        puts_("endif");
        if (skip_depth == if_depth) { skip_depth = 0; }
        if_depth -= 1;
    }
    else if (r < 790) { puts_(chance(60) ? "include \"h1.h\"" : chance(50) ? "include \"h2.h\"" : chance(50) ? "include <h3.h>" : "include \"h4.h\""); }
    else if (r < 800) { if (odd()) { puts_("include \"missing.h\""); } }
    else if (r < 815) { if (odd()) { puts_(chance(40) ? "pragma once" : chance(50) ? "pragma pack(1)" : "pragma GCC diagnostic push"); } }
    else if (r < 822) { if (odd()) { puts_(chance(50) ? "line 100" : "error no"); } }
    else if (r < 840) { }
    else if (r < 850) { if (odd()) { puts_(c23 ? "elifdef X" : "warning w"); } }
    else if (r < 870) { if (odd() || if_depth != 0) { puts_("endif"); if (skip_depth == if_depth) { skip_depth = 0; } if (if_depth != 0) { if_depth -= 1; } } }
    else if (r < 880) { if (odd()) { puts_("else"); } }
    else if (r < 900) { if (odd()) { run(1 + below(3)); } }
    else
    {
        puts_(chance(50) ? "if 0" : "ifdef UNDEFINED_NAME");
        if_depth += 1;
        else_seen &= ~(UINT64_C(1) << (if_depth & 63u));
        if (skip_depth == 0) { skip_depth = if_depth; }
    }
    if (chance(12)) { putc_(' '); comment(); if (text[length - 1] == '\n') { length -= 1; } }
    if (chance(5) && odd()) { putc_(' '); run(1); }
    in_directive = false;
    putc_('\n');
}

static void generate(uint32_t pieces)
{
    length = 0;
    in_directive = false;
    in_args = false;
    if_depth = 0;
    skip_depth = 0;
    else_seen = 0;
    memset(macro_kind, 0, sizeof(macro_kind));
    memset(macro_params, 0, sizeof(macro_params));
    memset(macro_variadic, 0, sizeof(macro_variadic));
    const uint32_t directive_rate = 1 + below(12);
    for (uint32_t i = 0; i < pieces; i += 1)
    {
        if (below(100) < directive_rate) { directive(); }
        else { run(1 + below(12)); if (chance(40)) { putc_('\n'); } }
    }
    // Most texts close their groups.
    while (if_depth != 0 && (chance(97) || !odd()))
    {
        line_start();
        puts_("#endif\n");
        if (skip_depth == if_depth) { skip_depth = 0; }
        if_depth -= 1;
    }
    const uint32_t ending = below(100);
    if (padded)
    {
        putc_('\n');
        for (uint32_t i = 0; i < 200; i += 1) { putc_(i % 50u == 49u ? '\n' : ' '); }
    }
    else if (ending < 30) { putc_('\n'); }
    else if (ending < 40) { puts_("\n/* the end */\n"); }
    else if (ending < 45) { puts_("\n// the end"); }
    else if (ending < 50) { for (uint32_t i = 60 + below(100); i != 0; i -= 1) { putc_(' '); } }
    else if (ending < 55) { puts_("/* a comment that goes on to the end, and is longer than the file's tail is, so that the tail starts inside it: "
                                  "0123456789 0123456789 0123456789 0123456789 0123456789 0123456789 0123456789 0123456789 0123456789 */"); }
    else if (ending < 60) { puts_("\nint ending = __LINE__;\n"); }
}

// The reasons the base front left, counted.
enum { REASONS = 256 };
static const char* reason_text[REASONS];
static uint64_t reason_count[REASONS];
static void count_reason(const char* reason)
{
    uint32_t i = 0;
    while (i < REASONS - 1 && reason_text[i] != NULL && strcmp(reason_text[i], reason) != 0) { i += 1; }
    reason_text[i] = reason;
    reason_count[i] += 1;
}

// A front that doesn't come back within two seconds is stopped: its call counts as a hang.
static sigjmp_buf hang_jump;
static void on_alarm(int signal_number)
{
    (void)signal_number;
    siglongjmp(hang_jump, 1);
}

static uint8_t* kinds[2];
static uint64_t* canon[2];

static uint32_t case_flags;
static void save(const char* name, uint64_t id)
{
    char path[256];
    snprintf(path, sizeof(path), "%s-%llu-f%u.c", name, (unsigned long long)id, case_flags);
    FILE* file = fopen(path, "wb");
    if (file != NULL)
    {
        fwrite(text, 1, length, file);
        fclose(file);
    }
}

int main(int argc, char** argv)
{
    uint64_t seed = 1;
    uint64_t cases = 1000;
    uint32_t max_pieces = 400;
    uint64_t only = UINT64_MAX;
    const char* dir = NULL;
    bool keep_going = false;
    bool verbose = false;
    const char* save_reason = NULL;
    uint32_t force_wild = UINT32_MAX;
    uint32_t saved = 0;
    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) { seed = strtoull(argv[++i], NULL, 10); }
        else if (strcmp(argv[i], "--cases") == 0 && i + 1 < argc) { cases = strtoull(argv[++i], NULL, 10); }
        else if (strcmp(argv[i], "--pieces") == 0 && i + 1 < argc) { max_pieces = (uint32_t)strtoul(argv[++i], NULL, 10); }
        else if (strcmp(argv[i], "--only") == 0 && i + 1 < argc) { only = strtoull(argv[++i], NULL, 10); }
        else if (strcmp(argv[i], "--dir") == 0 && i + 1 < argc) { dir = argv[++i]; }
        else if (strcmp(argv[i], "--keep-going") == 0) { keep_going = true; }
        else if (strcmp(argv[i], "--verbose") == 0) { verbose = true; }
        else if (strcmp(argv[i], "--save-reason") == 0 && i + 1 < argc) { save_reason = argv[++i]; }
        else if (strcmp(argv[i], "--wild") == 0 && i + 1 < argc) { force_wild = (uint32_t)strtoul(argv[++i], NULL, 10); }
    }
    char* const area = mmap(NULL, TEXT_MAX + 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    char* const build = malloc(TEXT_MAX);
    for (int i = 0; i < 2; i += 1)
    {
        kinds[i] = malloc(TOKENS_MAX);
        canon[i] = malloc((size_t)TOKENS_MAX * 8);
    }
    if (area == MAP_FAILED || build == NULL || mprotect(area + TEXT_MAX, 4096, PROT_NONE) != 0) { return 2; }
    uint64_t whole = 0, both_leave = 0, base_only = 0, head_only = 0, failures = 0, bytes = 0, step_reason = 0, base_hangs = 0;
    uint64_t class_cases[4] = { 0 }, class_whole[4] = { 0 };
    signal(SIGALRM, on_alarm);
    for (uint64_t c = 0; c < cases && (failures == 0 || keep_going); c += 1)
    {
        rng_state = (seed * UINT64_C(0x9e3779b97f4a7c15)) ^ (c * UINT64_C(0xbf58476d1ce4e5b9)) ^ UINT64_C(0x94d049bb133111eb);
        (void)rng();
        uint32_t flags = (chance(50) ? 1u : 0u) | (chance(25) ? 2u : 0u) | (chance(10) ? 4u : 0u);
        c23 = (flags & 2u) != 0;
        case_flags = flags;
        const uint32_t wild_class = below(100);
        wildness = force_wild != UINT32_MAX ? force_wild : wild_class < 62 ? 0 : wild_class < 82 ? 1 : wild_class < 94 ? 4 : 100;
        const uint32_t size_class = below(100);
        const uint32_t pieces = size_class < 30 ? below(12) : size_class < 80 ? below(max_pieces) : size_class < 97 ? below(max_pieces * 6u) : below(max_pieces * 40u);
        text = build;
        padded = chance(70);
        flags |= padded ? 0u : 16u;
        generate(pieces);
        if (only != UINT64_MAX && c != only) { continue; }
        // The text ends where the unreadable page starts.
        text = area + TEXT_MAX - length;
        memcpy(text, build, length);
        bytes += length;
        const char* bail_base = NULL;
        const char* bail_head = NULL;
        uint32_t count_base = 0;
        if (sigsetjmp(hang_jump, 1) == 0)
        {
            alarm(1);
            count_base = front_base(text, length, 0, flags, dir, kinds[0], canon[0], TOKENS_MAX, &bail_base);
            alarm(0);
        }
        else
        {
            base_hangs += 1;
            if (verbose) { printf("case %llu: base hangs\n", (unsigned long long)c); }
            continue;
        }
        const uint32_t steps[4] = { 0, 1, 2 + below(2), 4 + below(60) };
        uint32_t count_first = 0;
        const char* bail_first = NULL;
        bool failed = false;
        for (uint32_t s = 0; s < 4 && !failed; s += 1)
        {
            uint32_t count_head = 0;
            if (sigsetjmp(hang_jump, 1) == 0)
            {
                alarm(1);
                count_head = front_head(text, length, steps[s], flags, dir, kinds[1], canon[1], TOKENS_MAX, &bail_head);
                alarm(0);
            }
            else
            {
                printf("case %llu (seed %llu): head hangs with step %u\n", (unsigned long long)c, (unsigned long long)seed, steps[s]);
                failed = true;
                break;
            }
            if (s == 0)
            {
                count_first = count_head;
                bail_first = bail_head;
                class_cases[wildness == 0 ? 0 : wildness == 1 ? 1 : wildness == 4 ? 2 : 3] += 1;
                if (bail_base == NULL && bail_head == NULL) { whole += 1; class_whole[wildness == 0 ? 0 : wildness == 1 ? 1 : wildness == 4 ? 2 : 3] += 1; }
                else if (bail_base != NULL && bail_head != NULL)
                {
                    both_leave += 1;
                    count_reason(bail_base);
                    if (save_reason != NULL && saved < 4 && strcmp(save_reason, bail_base) == 0)
                    {
                        save("reason", c);
                        saved += 1;
                        printf("case %llu: reason at about line %u (head's)\n", (unsigned long long)c, front_bail_line);
                    }
                }
                else if (bail_base != NULL)
                {
                    base_only += 1;
                    if (verbose) { printf("case %llu: only base leaves: %s\n", (unsigned long long)c, bail_base); save("baseonly", c); }
                }
                else
                {
                    head_only += 1;
                    if (verbose) { printf("case %llu: only head leaves: %s\n", (unsigned long long)c, bail_head); save("headonly", c); }
                }
            }
            else if ((bail_head == NULL) != (bail_first == NULL))
            {
                printf("case %llu (seed %llu): head with step %u %s, with its default step %s\n", (unsigned long long)c, (unsigned long long)seed, steps[s],
                       bail_head != NULL ? bail_head : "stays", bail_first != NULL ? bail_first : "stays");
                failed = true;
            }
            else if (bail_head != NULL && bail_first != NULL && strcmp(bail_head, bail_first) != 0)
            {
                step_reason += 1;
            }
            if (!failed && bail_base == NULL && bail_head == NULL)
            {
                bool same = count_head == count_base;
                uint32_t at = 0;
                while (same && at < count_head)
                {
                    same = kinds[0][at] == kinds[1][at] && canon[0][at] == canon[1][at];
                    at += same ? 1u : 0u;
                }
                if (!same)
                {
                    printf("case %llu (seed %llu): step %u: streams differ at token %u (base %u tokens, head %u): base %u/%llx head %u/%llx\n", (unsigned long long)c,
                           (unsigned long long)seed, steps[s], at, count_base, count_head, at < count_base ? kinds[0][at] : 0u,
                           at < count_base ? (unsigned long long)canon[0][at] : 0ull, at < count_head ? kinds[1][at] : 0u,
                           at < count_head ? (unsigned long long)canon[1][at] : 0ull);
                    failed = true;
                }
            }
            (void)count_first;
        }
        if (failed)
        {
            failures += 1;
            save("fail", c);
        }
        else if (only != UINT64_MAX)
        {
            save("case", c);
        }
    }
    printf("seed %llu: %llu cases, %llu bytes: %llu whole streams, %llu both leave, %llu only base leaves, %llu only head leaves, %llu reasons differ by step, %llu base hangs, %llu failures\n",
           (unsigned long long)seed, (unsigned long long)cases, (unsigned long long)bytes, (unsigned long long)whole, (unsigned long long)both_leave,
           (unsigned long long)base_only, (unsigned long long)head_only, (unsigned long long)step_reason, (unsigned long long)base_hangs, (unsigned long long)failures);
    printf("whole streams by oddness (none, 1%%, 4%%, all): %llu/%llu %llu/%llu %llu/%llu %llu/%llu\n", (unsigned long long)class_whole[0], (unsigned long long)class_cases[0],
           (unsigned long long)class_whole[1], (unsigned long long)class_cases[1], (unsigned long long)class_whole[2], (unsigned long long)class_cases[2],
           (unsigned long long)class_whole[3], (unsigned long long)class_cases[3]);
    for (uint32_t i = 0; verbose && i < REASONS && reason_text[i] != NULL; i += 1)
    {
        printf("%8llu %s\n", (unsigned long long)reason_count[i], reason_text[i]);
    }
    return failures != 0 ? 1 : 0;
}
