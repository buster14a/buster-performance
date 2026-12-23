// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// The rules of "Three facts about a constant" in buster's docs/c-types-and-constants.md, on random expressions: each
// expression is built together with what the rules say about it, and clang is asked four questions about it:
//   value     enum { N = (E) };                          has it a value?
//   accepted  __builtin_choose_expr((E), 1, 2)           is it an integer constant expression, by ISO C or as an extension?
//   ISO       _Static_assert((E) == (E), "")             ... without a report under -pedantic-errors?
//   folded    char a[((E) & 7) + 1];                     at file scope, where C17 allows no variable length
// usage: rules CLANG [COUNT [SEED]]; build: clang -std=gnu17 -O2 -Wall -Wextra -Werror rules.c -o rules -lm
//
// Nothing is compared where C17 decides against clang: a cast of a floating constant that isn't evaluated and doesn't fit, one to
// _Bool, a signed left shift that isn't representable. Nor for a __builtin_constant_p with a side effect around another one.
// The ISO question isn't compared where the text has GNU C that is reported wherever it stands: `_Alignof x`, `c ?: b`, an
// imaginary constant, an array size that isn't ISO. The counts say how many.
#define _GNU_SOURCE
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RULES_TEXT 1024
#define RULES_MAX_DEPTH 4

typedef enum Grade
{
    GRADE_NO,
    GRADE_NOT_EVALUATED, // only where it isn't evaluated
    GRADE_YES,
} Grade;

typedef struct Expr Expr;
struct Expr
{
    char text[RULES_TEXT];
    double d;   // a floating expression's value
    int64_t i;  // an integer's
    bool floating;
    bool wide;  // 64 bits, else 32
    bool uns;
    bool known;
    Grade accepted;
    Grade iso;
    bool literal;     // the first mark: a floating constant as written
    bool asks;        // the second: a call of __builtin_constant_p
    bool overflows;   // its evaluation meets an overflow or the like
    bool unforgiven;  // ... elsewhere than in an operand that a __builtin_constant_p chose
    bool provisional; // ... or a __builtin_constant_p of something that isn't constant
    bool by_zero;     // ... or a floating division by zero, which has a value and isn't ISO C
    bool effects;     // its text has a call or an assignment
    bool gnu;         // its text has GNU C syntax that -pedantic-errors reports wherever it stands, evaluated or not
    bool skip;        // a part of it isn't compared: C17 decides against clang, or clang answers each question in its own way
};

static uint64_t rules_state;

static uint32_t rules_random(uint32_t n)
{
    rules_state ^= rules_state << 13;
    rules_state ^= rules_state >> 7;
    rules_state ^= rules_state << 17;
    return (uint32_t)((rules_state >> 20) % n);
}

static Grade grade_weaker(Grade a, Grade b)
{
    return a < b ? a : b;
}

// Joins text; an expression that gets too long is given up by the caller (rules_fits).
static void rules_join(Expr* e, const char* a, const char* b, const char* c, const char* d, const char* f)
{
    snprintf(e->text, sizeof(e->text), "%s%s%s%s%s", a, b, c, d, f);
}

// The value cut to the type.
static void rules_cut(Expr* e)
{
    e->i = e->wide ? e->i : (e->uns ? (int64_t)(uint32_t)e->i : (int64_t)(int32_t)e->i);
}

static Expr rules_integer(const char* text, int64_t value)
{
    Expr e = {
        .i = value,
        .known = true,
        .accepted = GRADE_YES,
        .iso = GRADE_YES,
    };
    snprintf(e.text, sizeof(e.text), "%s", text);
    return e;
}

static Expr rules_unknown(const char* text)
{
    Expr e = { 0 };
    snprintf(e.text, sizeof(e.text), "%s", text);
    return e;
}

static Expr rules_floating(const char* text, double value, bool marked)
{
    Expr e = {
        .d = value,
        .floating = true,
        .known = true,
        .literal = marked,
    };
    snprintf(e.text, sizeof(e.text), "%s", text);
    return e;
}

static Expr rules_leaf(bool floating)
{
    static const char* const numbers[] = { "0", "1", "2", "3", "5", "31", "99" };
    static const int64_t values[] = { 0, 1, 2, 3, 5, 31, 99 };
    const uint32_t r = rules_random(21u);
    Expr e;
    if (floating)
    {
        static const char* const reals[] = { "0.0", "0.5", "1.5", "2.9", "1e30", "2.5", "1e400" };
        static const double real_values[] = { 0.0, 0.5, 1.5, 2.9, 1e30, 2.5, INFINITY };
        const uint32_t k = rules_random(7u);
        e = rules_floating(reals[k], real_values[k], k < 6u);
    }
    else if (r < 9u)
    {
        const uint32_t k = rules_random(7u);
        e = rules_integer(numbers[k], values[k]);
    }
    else
    {
        switch (r)
        {
            case 9u: e = rules_integer("__INT_MAX__", INT_MAX); break;
            case 10u: e = rules_integer("E3", 3); break;
            case 11u: e = rules_integer("'a'", 'a'); break;
            case 12u: e = rules_integer("(-__INT_MAX__ - 1)", INT_MIN); break;
            case 13u: e = rules_unknown("x"); break;
            case 14u:
            case 15u:
                e = rules_unknown(r == 14u ? "f()" : "(x = 1)");
                e.effects = true;
                break;
            case 16u:
                // A `const` object: a value, and no constant expression.
                e = rules_integer("k4", 4);
                e.accepted = GRADE_NO;
                e.iso = GRADE_NO;
                break;
            case 17u:
                e = rules_integer("sizeof(int (*)[x])", 8);
                e.wide = true;
                e.uns = true;
                break;
            case 19u:
                // An imaginary constant isn't a floating constant that a cast may take.
                e = rules_integer("(int)2.0i", 0);
                e.accepted = GRADE_NO;
                e.iso = GRADE_NO;
                e.gnu = true;
                break;
            case 18u:
                e = rules_unknown("sizeof(char[x])");
                e.wide = true;
                e.uns = true;
                break;
            default:
                e = rules_integer("_Alignof(x)", 4);
                e.wide = true;
                e.uns = true;
                e.iso = GRADE_NO;
                e.gnu = true;
                break;
        }
    }
    return e;
}

static bool rules_true(const Expr* e)
{
    return e->floating ? e->d != 0.0 : e->i != 0;
}

// What the evaluated operand B adds to E.
static void rules_meets(Expr* e, const Expr* b)
{
    e->overflows = e->overflows || b->overflows;
    e->unforgiven = e->unforgiven || b->unforgiven;
    e->provisional = e->provisional || b->provisional;
    e->by_zero = e->by_zero || b->by_zero;
}

static void rules_inherits(Expr* e, const Expr* b)
{
    e->gnu = e->gnu || b->gnu;
    e->skip = e->skip || b->skip;
    e->effects = e->effects || b->effects;
}

// Parentheses and what counts as such: everything stays, the marks too.
static Expr rules_same(Expr a, uint32_t how)
{
    static const char* const before[] = { "(", "(__extension__ ", "_Generic(0, int: ", "__builtin_choose_expr(1, " };
    static const char* const after[] = { ")", ")", ")", ", 0)" };
    Expr e = a;
    rules_join(&e, before[how], a.text, after[how], "", "");
    return e;
}

static Expr rules_cast(Expr a, uint32_t to)
{
    static const char* const names[] = { "(int)", "(long)", "(unsigned)", "(signed char)", "(_Bool)", "(double)" };
    Expr e = a;
    e.literal = false; // a cast keeps only the second mark
    if (to == 5u)
    {
        e.floating = true;
        e.d = a.floating ? a.d : (a.uns && a.wide ? (double)(uint64_t)a.i : (double)a.i);
        e.accepted = GRADE_NO;
        e.iso = GRADE_NO;
    }
    else
    {
        static const double least[] = { -2147483649.0, -9223372036854775809.0, -1.0, -129.0, 0.0 };
        static const double most[] = { 2147483648.0, 9223372036854775808.0, 4294967296.0, 128.0, 0.0 };
        static const int64_t nearest[][2] = { { INT_MIN, INT_MAX }, { INT64_MIN, INT64_MAX }, { 0, UINT32_MAX }, { -128, 127 }, { 0, 1 } };
        e.floating = false;
        e.wide = to == 1u;
        e.uns = to == 2u;
        if (a.floating)
        {
            const bool fits = to == 4u || (a.d > least[to] && a.d < most[to]) || (to == 1u && a.d == -9223372036854775808.0);
            const Grade grade = !a.literal ? GRADE_NO : (fits ? GRADE_YES : GRADE_NOT_EVALUATED);
            const double whole = trunc(a.d);
            e.i = to == 4u ? a.d != 0.0 : (fits ? (int64_t)whole : isnan(a.d) ? 0 : nearest[to][a.d > 0.0]);
            e.accepted = grade;
            e.iso = grade;
            e.overflows = a.overflows || (a.known && !fits);
            e.unforgiven = a.unforgiven || (a.known && !fits);
            // clang takes no value that `_Bool` as a number of one bit couldn't hold, nor one that doesn't fit but isn't evaluated.
            e.skip = a.skip || (a.literal && (!fits || (to == 4u && whole != 0.0 && whole != 1.0)));
        }
        else
        {
            e.i = to == 4u ? a.i != 0 : (to == 3u ? (int64_t)(int8_t)a.i : a.i);
            rules_cut(&e);
        }
    }
    rules_join(&e, names[to], a.text, "", "", "");
    return e;
}

static Expr rules_unary(Expr a, uint32_t op)
{
    static const char* const names[] = { "(-", "(+", "(!", "(~" };
    Expr e = a;
    e.literal = false;
    e.asks = false;
    if (a.floating && op != 3u)
    {
        e.d = op == 0u ? -a.d : a.d;
        e.floating = op != 2u;
        e.i = a.d == 0.0;
        e.wide = false;
        e.uns = false;
        e.accepted = GRADE_NO;
        e.iso = GRADE_NO;
    }
    else if (op == 2u)
    {
        e.i = a.i == 0;
        e.wide = false;
        e.uns = false;
    }
    else if (op == 3u)
    {
        e.i = ~a.i;
        rules_cut(&e);
    }
    else if (op == 0u)
    {
        const bool overflows = a.known && !a.uns && a.i == (a.wide ? INT64_MIN : INT_MIN);
        e.i = (int64_t)(0u - (uint64_t)a.i);
        rules_cut(&e);
        e.overflows = a.overflows || overflows;
        e.unforgiven = a.unforgiven || overflows;
        e.iso = overflows ? grade_weaker(a.iso, GRADE_NOT_EVALUATED) : a.iso;
    }
    rules_join(&e, names[op], a.text, ")", "", "");
    return e;
}

static Expr rules_binary(Expr a, Expr b, uint32_t op)
{
    static const char* const names[] = { " + ", " - ", " * ", " / ", " % ", " << ", " >> ", " < ", " == ", " & ", " , " };
    Expr e = { 0 };
    const bool compares = op == 7u || op == 8u;
    e.known = a.known && b.known;
    rules_meets(&e, &a);
    rules_meets(&e, &b);
    rules_inherits(&e, &a);
    rules_inherits(&e, &b);
    e.accepted = grade_weaker(a.accepted, b.accepted);
    e.iso = grade_weaker(a.iso, b.iso);
    if (op == 10u)
    {
        e.floating = b.floating;
        e.wide = b.wide;
        e.uns = b.uns;
        e.i = b.i;
        e.d = b.d;
        e.accepted = grade_weaker(e.accepted, GRADE_NOT_EVALUATED);
        e.iso = grade_weaker(e.iso, GRADE_NOT_EVALUATED);
    }
    else if (a.floating || b.floating)
    {
        const double x = a.floating ? a.d : (a.uns && a.wide ? (double)(uint64_t)a.i : (double)a.i);
        const double y = b.floating ? b.d : (b.uns && b.wide ? (double)(uint64_t)b.i : (double)b.i);
        e.floating = !compares;
        e.d = op == 0u ? x + y : op == 1u ? x - y : op == 2u ? x * y : op == 3u ? x / y : 0.0;
        e.i = op == 7u ? x < y : x == y;
        // A floating division by zero has a value. A NaN counts as an overflow.
        e.overflows = e.overflows || (e.known && e.floating && isnan(e.d));
        e.unforgiven = e.unforgiven || (e.known && e.floating && isnan(e.d));
        e.by_zero = e.by_zero || (e.known && op == 3u && y == 0.0);
        e.accepted = GRADE_NO;
        e.iso = GRADE_NO;
    }
    else
    {
        const bool shifts = op == 5u || op == 6u;
        const bool wide = shifts ? a.wide : a.wide || b.wide;
        const bool uns = shifts ? a.uns : (a.uns && (a.wide || !b.wide)) || (b.uns && (b.wide || !a.wide));
        Expr l = a;
        Expr r = b;
        l.wide = wide;
        l.uns = uns;
        rules_cut(&l);
        if (!shifts)
        {
            r.wide = wide;
            r.uns = uns;
            rules_cut(&r);
        }
        const int64_t least = wide ? INT64_MIN : INT_MIN;
        const uint32_t width = wide ? 64u : 32u;
        const __int128 x = uns ? (__int128)(uint64_t)l.i : (__int128)l.i;
        const __int128 y = uns ? (__int128)(uint64_t)r.i : (__int128)r.i;
        e.wide = wide && !compares;
        e.uns = uns && !compares;
        bool overflows = false;
        __int128 z = 0;
        if (op <= 2u)
        {
            z = op == 0u ? x + y : op == 1u ? x - y : x * y;
            overflows = !uns && (z < least || z > (wide ? (__int128)INT64_MAX : (__int128)INT_MAX));
        }
        else if (op == 3u || op == 4u)
        {
            const bool no_value = e.known && y == 0;
            const bool out = e.known && !uns && x == least && y == -1;
            z = no_value ? 0 : (op == 3u ? x / (y == 0 ? 1 : y) : x % (y == 0 ? 1 : y));
            overflows = out;
            e.known = e.known && !no_value;
            e.accepted = no_value || out ? grade_weaker(e.accepted, GRADE_NOT_EVALUATED) : e.accepted;
            e.iso = no_value || out ? grade_weaker(e.iso, GRADE_NOT_EVALUATED) : e.iso;
        }
        else if (shifts)
        {
            // Out of range, clang shifts by the largest count there is, and by a negative count the other way.
            const bool opposite = !b.uns && b.i < 0;
            const uint64_t size = opposite ? 0u - (uint64_t)b.i : (uint64_t)b.i;
            const bool out = opposite || size >= width;
            const uint32_t count = size >= width ? width - 1u : (uint32_t)size;
            const bool left = (op == 5u) != opposite;
            z = left ? (__int128)((unsigned __int128)x << count) : x >> count;
            const bool lost = left && !uns && !out && (x < 0 || z > (wide ? (__int128)INT64_MAX : (__int128)INT_MAX));
            overflows = out || lost;
            // clang reports only what doesn't fit into the unsigned type of the same size, or a negative left operand.
            const __int128 limit = wide ? (__int128)UINT64_MAX : (__int128)UINT32_MAX;
            e.skip = e.skip || (e.known && lost && x >= 0 && z <= limit);
        }
        else
        {
            z = op == 7u ? x < y : op == 8u ? x == y : x & y;
        }
        overflows = overflows && e.known;
        e.i = (int64_t)z;
        rules_cut(&e);
        e.overflows = e.overflows || overflows;
        e.unforgiven = e.unforgiven || overflows;
        e.iso = overflows ? grade_weaker(e.iso, GRADE_NOT_EVALUATED) : e.iso;
    }
    rules_join(&e, "(", a.text, names[op], b.text, ")");
    return e;
}

// The grade of a selection: its condition is evaluated, TAKEN is, LEFT_OUT isn't (either can be missing).
static Grade rules_selects(Grade condition, const Grade* taken, const Grade* left_out)
{
    Grade result = condition;
    if ((taken != NULL && *taken == GRADE_NO) || (left_out != NULL && *left_out == GRADE_NO))
    {
        result = GRADE_NO;
    }
    else if (condition == GRADE_YES && taken != NULL)
    {
        result = *taken;
    }
    return result;
}

static Expr rules_logical(Expr a, Expr b, bool either)
{
    Expr e = { 0 };
    // Without a value for the condition nothing is taken; then no grade depends on which.
    const bool decided = a.known && rules_true(&a) == either;
    e.accepted = rules_selects(a.accepted, decided ? NULL : &b.accepted, decided ? &b.accepted : NULL);
    e.iso = rules_selects(a.iso, decided ? NULL : &b.iso, decided ? &b.iso : NULL);
    e.known = a.known && (decided || b.known);
    e.i = decided ? either : rules_true(&b);
    rules_meets(&e, &a);
    if (!decided)
    {
        rules_meets(&e, &b);
    }
    rules_inherits(&e, &a);
    rules_inherits(&e, &b);
    rules_join(&e, "(", a.text, either ? " || " : " && ", b.text, ")");
    return e;
}

static Expr rules_conditional(Expr c, Expr t, Expr f, bool gnu)
{
    Expr e = { 0 };
    const bool first = rules_true(&c);
    const Expr* const taken = first ? &t : &f;
    const Expr* const left = first ? &f : &t;
    e.floating = t.floating || f.floating;
    e.wide = !e.floating && (t.wide || f.wide);
    e.uns = !e.floating && ((t.uns && (t.wide || !f.wide)) || (f.uns && (f.wide || !t.wide)));
    e.known = c.known && taken->known;
    e.d = taken->floating ? taken->d : (taken->uns && taken->wide ? (double)(uint64_t)taken->i : (double)taken->i);
    e.i = taken->i;
    rules_cut(&e);
    if (c.asks && !gnu)
    {
        e.accepted = e.known ? GRADE_YES : GRADE_NO;
        e.iso = e.accepted;
    }
    else if (c.known)
    {
        e.accepted = rules_selects(c.accepted, &taken->accepted, &left->accepted);
        e.iso = rules_selects(c.iso, &taken->iso, &left->iso);
    }
    else
    {
        // Two operands that aren't evaluated, by the weakest of all three.
        e.accepted = grade_weaker(grade_weaker(c.accepted, GRADE_NOT_EVALUATED), t.accepted == GRADE_NO || f.accepted == GRADE_NO ? GRADE_NO : GRADE_YES);
        e.iso = grade_weaker(grade_weaker(c.iso, GRADE_NOT_EVALUATED), t.iso == GRADE_NO || f.iso == GRADE_NO ? GRADE_NO : GRADE_YES);
    }
    e.accepted = e.floating ? GRADE_NO : e.accepted;
    e.iso = e.floating || gnu ? GRADE_NO : e.iso;
    rules_meets(&e, &c);
    rules_meets(&e, taken);
    // Where __builtin_constant_p chooses, clang forgets an overflow in the operand taken, also for a builtin around it. The
    // document leaves that out. The size of an array that isn't accepted doesn't forgive it.
    e.unforgiven = e.unforgiven && !(c.asks && !gnu);
    rules_inherits(&e, &c);
    rules_inherits(&e, &t);
    rules_inherits(&e, &f);
    e.gnu = e.gnu || gnu;
    char rest[RULES_TEXT];
    snprintf(rest, sizeof(rest), "%s%s", gnu ? "" : t.text, " : ");
    rules_join(&e, "(", c.text, gnu ? " ?: " : " ? ", gnu ? "" : rest, f.text);
    strncat(e.text, ")", sizeof(e.text) - strlen(e.text) - 1u);
    return e;
}

// Operands whose own facts count for nothing, or only their value. An array's size is reported where it stands if it is
// accepted and not ISO, also inside `sizeof` and `_Alignof`.
static Expr rules_wraps(Expr a, uint32_t how)
{
    Expr e = { 0 };
    e.accepted = GRADE_YES;
    e.iso = GRADE_YES;
    e.known = true;
    e.gnu = a.gnu;
    e.skip = a.skip;
    e.wide = how != 3u && how != 4u;
    e.uns = e.wide;
    if (how == 0u)
    {
        rules_join(&e, "sizeof(", a.text, ")", "", "");
        e.i = a.floating || a.wide ? 8 : 4;
        // The size of what a.text is depends on its own type, which the generator knows only as 32 or 64 bits.
    }
    else if (how == 1u)
    {
        // An array's size: a constant only if the count is accepted.
        rules_join(&e, "sizeof(char[((", a.text, ") & 7) + 1])", "", "");
        const bool constant = a.accepted == GRADE_YES;
        e.known = constant;
        e.accepted = constant ? GRADE_YES : GRADE_NO;
        e.iso = constant && a.iso == GRADE_YES ? GRADE_YES : GRADE_NO;
        e.i = (a.i & 7) + 1;
        e.gnu = a.gnu || (constant && a.iso != GRADE_YES);
    }
    else if (how == 2u)
    {
        rules_join(&e, "_Alignof(char[((", a.text, ") & 7) + 1])", "", "");
        e.i = 1;
        e.gnu = a.gnu || (a.accepted == GRADE_YES && a.iso != GRADE_YES);
    }
    else if (how == 3u)
    {
        rules_join(&e, "__builtin_constant_p(", a.text, ")", "", "");
        e.i = a.known;
        e.asks = true;
        e.provisional = (!a.known || a.provisional) && !a.effects;
        e.effects = a.effects;
        // It holds another one that is 0 for want of a constant. For an array's size that has no value, and then this one's
        // side effect decides.
        e.skip = a.skip || (a.provisional && a.effects);
    }
    else
    {
        rules_join(&e, how == 4u ? "__builtin_popcount(" : "__builtin_offsetof(struct S, a[(", a.text, how == 4u ? ")" : ") & 7])", "", "");
        // The operand needs a value, and no overflow on the way to it.
        e.known = a.known;
        e.accepted = a.known && !a.unforgiven ? GRADE_YES : GRADE_NO;
        e.iso = a.by_zero ? GRADE_NO : e.accepted;
        e.by_zero = a.by_zero;
        e.effects = how == 4u && a.effects; // clang sees none in `offsetof`
        e.i = how == 4u ? __builtin_popcount((uint32_t)a.i) : (a.i & 7) * 4;
        e.overflows = a.overflows;
        e.unforgiven = a.unforgiven;
        e.provisional = a.provisional;
    }
    return e;
}

static Expr rules_expression(uint32_t depth, bool floating);

static Expr rules_any(uint32_t depth)
{
    return rules_expression(depth, rules_random(5u) == 0u);
}

static Expr rules_expression(uint32_t depth, bool floating)
{
    Expr e;
    const uint32_t r = rules_random(30u);
    if (depth == 0u || r < 5u)
    {
        e = rules_leaf(floating);
    }
    else if (r < 8u)
    {
        // `_Generic` decays nothing here: every operand is arithmetic.
        e = rules_same(rules_expression(depth - 1u, floating), rules_random(4u));
    }
    else if (r < 13u)
    {
        e = rules_cast(rules_expression(depth - 1u, rules_random(3u) != 0u), floating ? 5u : rules_random(5u));
    }
    else if (r < 15u)
    {
        e = floating ? rules_unary(rules_expression(depth - 1u, true), rules_random(2u)) : rules_unary(rules_expression(depth - 1u, false), rules_random(4u));
    }
    else if (r < 20u)
    {
        const uint32_t op = floating ? rules_random(4u) : rules_random(11u);
        e = rules_binary(rules_expression(depth - 1u, floating), rules_expression(depth - 1u, floating), op);
    }
    else if (r < 23u && !floating)
    {
        e = rules_logical(rules_any(depth - 1u), rules_any(depth - 1u), rules_random(2u) == 0u);
    }
    else if (r < 27u)
    {
        const bool gnu = rules_random(6u) == 0u;
        const Expr c = rules_random(4u) == 0u ? rules_wraps(rules_any(depth - 1u), 3u) : rules_expression(depth - 1u, false);
        e = rules_conditional(c, gnu ? c : rules_expression(depth - 1u, floating), rules_expression(depth - 1u, floating), gnu);
    }
    else
    {
        e = floating ? rules_leaf(true) : rules_wraps(rules_expression(depth - 1u, false), rules_random(6u));
    }
    return e;
}

// Asks clang about every expression at once; refused[i] is whether its line has an error.
static bool rules_ask(const char* clang, const char* path, const char* flags, const Expr* e, uint32_t count, const char* before, const char* after, bool twice, bool* refused)
{
    FILE* const file = fopen(path, "wb");
    char command[1024];
    fprintf(file, "struct S { int a[8]; }; extern int x; int f(void); enum { E3 = 3 }; const int k4 = 4;\n");
    for (uint32_t i = 0u; i < count; i += 1u)
    {
        fprintf(file, before, i);
        fprintf(file, twice ? "(%s) == (%s)" : "(%s)", e[i].text, e[i].text);
        fprintf(file, "%s\n", after);
        refused[i] = false;
    }
    fclose(file);
    snprintf(command, sizeof(command), "'%s' %s -ferror-limit=0 -fno-caret-diagnostics -fbracket-depth=4096 -fsyntax-only '%s' 2>&1", clang, flags, path);
    FILE* const pipe = popen(command, "r");
    char line[4096];
    const size_t n = strlen(path);
    while (pipe != NULL && fgets(line, sizeof(line), pipe) != NULL)
    {
        const uint32_t at = strncmp(line, path, n) == 0 && line[n] == ':' ? (uint32_t)strtoul(line + n + 1u, NULL, 10) : 0u;
        if (at >= 2u && at - 2u < count && strstr(line, " error: ") != NULL)
        {
            refused[at - 2u] = true;
        }
    }
    return pipe != NULL && pclose(pipe) != -1;
}

int main(int argc, char** argv)
{
    const char* const clang = argc > 1 ? argv[1] : "clang";
    const uint32_t count = argc > 2 ? (uint32_t)strtoul(argv[2], NULL, 10) : 20000u;
    rules_state = argc > 3 ? strtoull(argv[3], NULL, 10) * UINT64_C(0x9e3779b97f4a7c15) | 1u : UINT64_C(0x9e3779b97f4a7c15);
    Expr* const e = calloc(count, sizeof(*e));
    bool* const refused = calloc(count, sizeof(*refused));
    char path[] = "/tmp/rules.XXXXXX.c";
    const int fd = mkstemps(path, 2);
    uint32_t bad = 0u;
    if (e != NULL && refused != NULL && fd >= 0)
    {
        for (uint32_t i = 0u; i < count;)
        {
            e[i] = rules_expression(1u + rules_random(RULES_MAX_DEPTH), false);
            i += strlen(e[i].text) < RULES_TEXT / 2u ? 1u : 0u;
        }
        static const char* const names[] = { "value", "accepted", "ISO", "folded" };
        static const char* const before[] = { "enum { N%u = ", "int a%u = __builtin_choose_expr(", "_Static_assert(", "char a%u[(" };
        static const char* const after[] = { " };", ", 1, 2);", ", \"\");", " & 7) + 1];" };
        for (uint32_t q = 0u; q < 4u; q += 1u)
        {
            uint32_t yes = 0u;
            uint32_t skipped = 0u;
            uint32_t wrong = 0u;
            rules_ask(clang, path, q == 2u ? "-std=c17 -pedantic-errors" : "-std=gnu17 -w", e, count, before[q], after[q], q == 2u, refused);
            for (uint32_t i = 0u; i < count; i += 1u)
            {
                const Expr* const x = &e[i];
                const bool folds = x->accepted == GRADE_YES || (x->known && !x->overflows && !x->provisional);
                const bool says = q == 0u ? x->known : q == 1u ? x->accepted == GRADE_YES : q == 2u ? x->iso == GRADE_YES : folds;
                const bool skip = x->skip || (q == 2u && x->gnu);
                skipped += skip ? 1u : 0u;
                yes += !skip && !refused[i] ? 1u : 0u;
                if (!skip && says == refused[i])
                {
                    wrong += 1u;
                    if (wrong <= 12u)
                    {
                        printf("%s: the rules say %s, clang %s: %s\n", names[q], says ? "yes" : "no", refused[i] ? "no" : "yes", x->text);
                    }
                }
            }
            printf("%-9s %u expressions: %u yes, %u no, %u not compared, %u predicted wrongly\n", names[q], count, yes, count - yes - skipped, skipped, wrong);
            bad += wrong;
        }
        (void)remove(path);
    }
    free(e);
    free(refused);
    return bad == 0u ? 0 : 1;
}
