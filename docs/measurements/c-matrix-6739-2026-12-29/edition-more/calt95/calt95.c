/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
/* C95 conformance controls for #6739: compile with -DBUSTER_CASE=1..16. */

#if BUSTER_CASE == 1
/* and, or, and not with logical result values. */
#include <iso646.h>
int main(void) {
    int a = 2, b = 0, c = 3;
    return ((a and not b) == 1) and ((b or c) == 1)
        and (not b == 1) and (not c == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 2
/* not_eq produces inequality and composes with and/or/not. */
#include <iso646.h>
int main(void) {
    int a = 3, b = 4;
    return (a not_eq b) and not (a == b)
        and (a not_eq 3 or b not_eq 4) == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 3
/* bitand, bitor, and xor keep their C precedence. */
#include <iso646.h>
int main(void) {
    int a = 6, b = 3;
    return ((a bitand b) == 2) and ((a bitor b) == 7)
        and ((a xor b) == 5) and ((a bitand b xor b) == 1) ? 0 : 1;
}
#elif BUSTER_CASE == 4
/* compl and the three bitwise compound assignments. */
#include <iso646.h>
int main(void) {
    unsigned int u = 0u;
    int a = 6, o = 8, e = 7;
    a and_eq 3;
    o or_eq 1;
    e xor_eq 2;
    return (compl u) == (0u - 1u) and a == 2 and o == 9 and e == 5 ? 0 : 1;
}
#elif BUSTER_CASE == 5
/* Digraph brackets and braces in an array declaration. */
int main(void) {
    int a<:3:> = <% 1, 2, 3 %>;
    return a<:0:> == 1 && a<:2:> == 3 ? 0 : 1;
}
#elif BUSTER_CASE == 6
/* Digraph braces in function, struct, initializer, and if. */
int main(void) <%
    struct s <% int x; int y<:2:>; %> v = <% 3, <% 4, 5 %> %>;
    int z = 1;
    if (v.y<:1:> == 5) <% z = 0; %> else <% z = 2; %>
    return v.x == 3 && z == 0 ? 0 : 1;
%>
#elif BUSTER_CASE == 7
/* %: introduces object-like and function-like macros. */
%:define BASE 20
%:define ADD(x) ((x) + 2)
int main(void) {
    return ADD(BASE) == 22 ? 0 : 1;
}
#elif BUSTER_CASE == 8
/* %: introduces include and conditional directives. */
%:include <iso646.h>
%:if 1
int main(void) {
    int x = 1;
    return (x and not (x not_eq 1)) ? 0 : 1;
}
%:else
#error inactive
%:endif
#elif BUSTER_CASE == 9
/* %:%: concatenates identifier tokens in a macro. */
%:define JOIN(a, b) a %:%: b
int main(void) {
    int JOIN(v, alue) = 42;
    return value == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 10
/* %:%: pastes expanded macro arguments into a number. */
#define CAT(a, b) a %:%: b
#define XCAT(a, b) CAT(a, b)
#define ONE 1
#define TWO 2
int main(void) {
    return XCAT(ONE, TWO) == 12 ? 0 : 1;
}
#elif BUSTER_CASE == 11
/* Nested indexing through a separate index array. */
int main(void) {
    int a[2][2] = { { 1, 2 }, { 3, 4 } };
    int i[2] = { 1, 0 };
    return a[i[0]][i[1]] == 3 ? 0 : 1;
}
#elif BUSTER_CASE == 12
/* Nested indexing in three dimensions and through a pointer. */
int main(void) {
    int a[2][2][2] = { { { 1, 2 }, { 3, 4 } }, { { 5, 6 }, { 7, 8 } } };
    int *p = a[1][0];
    return p[1] == 6 && a[1][1][0] == 7 ? 0 : 1;
}
#elif BUSTER_CASE == 13
/* Nested indexing written with digraph brackets. */
int main(void) {
    int a<:2:><:2:> = <% <% 1, 2 %>, <% 3, 4 %> %>;
    int i<:2:> = <% 1, 1 %>;
    return a<:i<:0:>:><:i<:1:>:> == 4 ? 0 : 1;
}
#elif BUSTER_CASE == 14
/* Stringization preserves alternative-token spelling. */
#include <iso646.h>
#define S(x) #x
int main(void) {
    const char a[] = S(and), b[] = S(not_eq);
    return sizeof a == 4 && a[0] == 'a' && a[1] == 'n' && a[2] == 'd'
        && sizeof b == 7 && b[0] == 'n' && b[1] == 'o' && b[2] == 't'
        && b[3] == '_' && b[4] == 'e' && b[5] == 'q' ? 0 : 1;
}
#elif BUSTER_CASE == 15
/* Stringization preserves bracket and brace digraphs. */
#define S(x) #x
int main(void) {
    const char a[] = S(<:), b[] = S(:>), c[] = S(<%), d[] = S(%>);
    return sizeof a == 3 && a[0] == '<' && a[1] == ':'
        && sizeof b == 3 && b[0] == ':' && b[1] == '>'
        && sizeof c == 3 && c[0] == '<' && c[1] == '%'
        && sizeof d == 3 && d[0] == '%' && d[1] == '>' ? 0 : 1;
}
#elif BUSTER_CASE == 16
/* %: stringizes %: and %:%: without changing their spelling. */
%:define S(x) %:x
int main(void) {
    const char a[] = S(%:), b[] = S(%:%:);
    return sizeof a == 3 && a[0] == '%' && a[1] == ':'
        && sizeof b == 5 && b[0] == '%' && b[1] == ':' && b[2] == '%'
        && b[3] == ':' ? 0 : 1;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
