// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// ISO C99 flexible array members on allocated objects for #6739. Select one
// independent case with -DBUSTER_CASE=1..16; it exits 0 iff every check passes.

#include <stddef.h>
#include <stdlib.h>

#if BUSTER_CASE == 1
struct C1 { unsigned char tag; unsigned char v[]; };
int main(void)
{
    struct C1 *p = malloc(sizeof(struct C1) + 4 * sizeof(unsigned char));
    int ok = p != 0;
    if (ok) {
        p->tag = 90; p->v[0] = 0; p->v[1] = 127; p->v[2] = 200; p->v[3] = 255; p->v[2] = 201;
        ok = p->tag == 90 && p->v[0] == 0 && p->v[1] == 127 && p->v[2] == 201 && p->v[3] == 255 && sizeof(struct C1) == 1 && offsetof(struct C1, v) == 1;
    }
    free(p); return ok ? 0 : 1;
}
#elif BUSTER_CASE == 2
struct C2 { int count; int v[]; };
int main(void)
{
    struct C2 *p = malloc(sizeof(struct C2) + 4 * sizeof(int));
    int ok = p != 0;
    if (ok) {
        p->count = 4; p->v[0] = -7; p->v[1] = 0; p->v[2] = 13; p->v[3] = 42; p->v[1] += 9;
        ok = p->count == 4 && p->v[0] == -7 && p->v[1] == 9 && p->v[2] == 13 && p->v[3] == 42 && sizeof(struct C2) == 4 && offsetof(struct C2, v) == 4;
    }
    free(p); return ok ? 0 : 1;
}
#elif BUSTER_CASE == 3
struct C3 { int id; double scale; double w[]; };
int main(void)
{
    struct C3 *p = malloc(sizeof(struct C3) + 3 * sizeof(double));
    int ok = p != 0;
    if (ok) {
        p->id = 5; p->scale = 2.5; p->w[0] = 1.5; p->w[1] = -0.25; p->w[2] = 4.0;
        p->w[1] = p->w[1] * 8.0; p->w[2] = p->scale + p->w[0];
        ok = p->id == 5 && p->scale == 2.5 && p->w[0] == 1.5 && p->w[1] == -2.0 && p->w[2] == 4.0 && sizeof(struct C3) == 16 && offsetof(struct C3, w) == 16;
    }
    free(p); return ok ? 0 : 1;
}
#elif BUSTER_CASE == 4
struct C4E { unsigned char tag; int value; };
struct C4 { int count; struct C4E items[]; };
int main(void)
{
    struct C4 *p = malloc(sizeof(struct C4) + 2 * sizeof(struct C4E));
    int ok = p != 0;
    if (ok) {
        p->count = 2; p->items[0].tag = 10; p->items[0].value = -4; p->items[1].tag = 20; p->items[1].value = 8;
        p->items[0].value = p->items[1].value - p->items[0].value; p->items[1].tag = 21;
        ok = p->count == 2 && p->items[0].tag == 10 && p->items[0].value == 12 && p->items[1].tag == 21 && p->items[1].value == 8
            && sizeof(struct C4) == 4 && offsetof(struct C4, items) == 4 && sizeof(struct C4E) == 8;
    }
    free(p); return ok ? 0 : 1;
}
#elif BUSTER_CASE == 5
struct C5 { unsigned char count; unsigned char v[]; };
int main(void)
{
    struct C5 *a = malloc(sizeof(struct C5) + 3 * sizeof(unsigned char)), *b = malloc(sizeof(struct C5) + 5 * sizeof(unsigned char));
    int ok = a != 0 && b != 0 && a != b;
    if (ok) {
        a->count = 3; a->v[0] = 1; a->v[1] = 2; a->v[2] = 3;
        b->count = 5; b->v[0] = 10; b->v[1] = 20; b->v[2] = 30; b->v[3] = 40; b->v[4] = 50;
        a->v[1] = 9; b->v[3] = 41;
        ok = a->count == 3 && a->v[0] == 1 && a->v[1] == 9 && a->v[2] == 3
            && b->count == 5 && b->v[0] == 10 && b->v[1] == 20 && b->v[2] == 30 && b->v[3] == 41 && b->v[4] == 50
            && sizeof(struct C5) == 1 && offsetof(struct C5, v) == 1;
    }
    free(a); free(b); return ok ? 0 : 1;
}
#elif BUSTER_CASE == 6
struct C6 { int n; int bias; int v[]; };
int main(void)
{
    struct C6 *a = malloc(sizeof(struct C6) + 2 * sizeof(int)), *b = malloc(sizeof(struct C6) + 4 * sizeof(int));
    int ok = a != 0 && b != 0 && a != b;
    if (ok) {
        a->n = 2; a->bias = -3; a->v[0] = 11; a->v[1] = 12;
        b->n = 4; b->bias = 5; b->v[0] = -1; b->v[1] = -2; b->v[2] = -3; b->v[3] = -4;
        a->v[1] = a->v[1] + a->bias; b->v[2] = b->v[2] * b->bias;
        ok = a->n == 2 && a->bias == -3 && a->v[0] == 11 && a->v[1] == 9
            && b->n == 4 && b->bias == 5 && b->v[0] == -1 && b->v[1] == -2 && b->v[2] == -15 && b->v[3] == -4
            && sizeof(struct C6) == 8 && offsetof(struct C6, v) == 8;
    }
    free(a); free(b); return ok ? 0 : 1;
}
#elif BUSTER_CASE == 7
struct C7 { unsigned char tag; double v[]; };
int main(void)
{
    struct C7 *p = malloc(sizeof(struct C7) + 2 * sizeof(double));
    int ok = p != 0;
    if (ok) {
        p->tag = 200; p->v[0] = 1.25; p->v[1] = -3.5;
        p->v[0] += 0.75; p->v[1] *= 2.0;
        ok = p->tag == 200 && p->v[0] == 2.0 && p->v[1] == -7.0 && sizeof(struct C7) == 8 && offsetof(struct C7, v) == 8;
    }
    free(p); return ok ? 0 : 1;
}
#elif BUSTER_CASE == 8
struct C8E { int id; double weight; };
struct C8 { unsigned char tag; int count; struct C8E items[]; };
int main(void)
{
    struct C8 *p = malloc(sizeof(struct C8) + 2 * sizeof(struct C8E));
    int ok = p != 0;
    if (ok) {
        p->tag = 9; p->count = 2; p->items[0].id = 3; p->items[0].weight = 1.5;
        p->items[1].id = 4; p->items[1].weight = -2.25;
        p->items[1].weight *= 2.0; p->items[0].id++;
        ok = p->tag == 9 && p->count == 2 && p->items[0].id == 4 && p->items[0].weight == 1.5
            && p->items[1].id == 4 && p->items[1].weight == -4.5
            && sizeof(struct C8) == 8 && offsetof(struct C8, items) == 8 && sizeof(struct C8E) == 16;
    }
    free(p); return ok ? 0 : 1;
}
#elif BUSTER_CASE == 9
struct C9 { double lead; unsigned char tail; unsigned char v[]; };
int main(void)
{
    struct C9 *p = malloc(sizeof(struct C9) + 5 * sizeof(unsigned char));
    int ok = p != 0;
    if (ok) {
        p->lead = 3.25; p->tail = 201; p->v[0] = 1; p->v[1] = 2; p->v[2] = 3; p->v[3] = 4; p->v[4] = 5;
        p->v[2] = 33; p->v[4] = 55;
        ok = p->lead == 3.25 && p->tail == 201 && p->v[0] == 1 && p->v[1] == 2 && p->v[2] == 33
            && p->v[3] == 4 && p->v[4] == 55 && sizeof(struct C9) == 16 && offsetof(struct C9, v) == 9;
    }
    free(p); return ok ? 0 : 1;
}
#elif BUSTER_CASE == 10
struct C10 { double lead; unsigned char tail; int v[]; };
int main(void)
{
    struct C10 *p = malloc(sizeof(struct C10) + 3 * sizeof(int));
    int ok = p != 0;
    if (ok) {
        p->lead = -1.5; p->tail = 17; p->v[0] = 100; p->v[1] = -200; p->v[2] = 300;
        p->v[0] += 25; p->v[1] = p->v[1] / 2;
        ok = p->lead == -1.5 && p->tail == 17 && p->v[0] == 125 && p->v[1] == -100 && p->v[2] == 300
            && sizeof(struct C10) == 16 && offsetof(struct C10, v) == 12;
    }
    free(p); return ok ? 0 : 1;
}
#elif BUSTER_CASE == 11
struct C11 { int count; unsigned char v[]; };
int main(void)
{
    struct C11 *p = malloc(sizeof(struct C11) + 4 * sizeof(unsigned char));
    int ok = p != 0;
    if (ok) {
        p->count = 4; p->v[0] = 255; p->v[1] = 254; p->v[2] = 100; p->v[3] = 7;
        p->v[0]++; p->v[1] += 2; p->v[2] = (unsigned char)(p->v[2] + 200); p->v[3] = (unsigned char)(p->v[3] - 10);
        ok = p->count == 4 && p->v[0] == 0 && p->v[1] == 0 && p->v[2] == 44 && p->v[3] == 253
            && sizeof(struct C11) == 4 && offsetof(struct C11, v) == 4;
    }
    free(p); return ok ? 0 : 1;
}
#elif BUSTER_CASE == 12
struct C12 { int n; int v[]; };
int main(void)
{
    struct C12 *p = malloc(sizeof(struct C12) + 3 * sizeof(int));
    int ok = p != 0;
    if (ok) {
        int *mid = &p->v[1];
        p->n = 3; p->v[0] = -10; p->v[1] = 20; p->v[2] = 30;
        *mid = *mid * 2 + 1; p->v[2] -= 50;
        ok = p->n == 3 && p->v[0] == -10 && p->v[1] == 41 && *mid == 41 && p->v[2] == -20
            && sizeof(struct C12) == 4 && offsetof(struct C12, v) == 4;
    }
    free(p); return ok ? 0 : 1;
}
#elif BUSTER_CASE == 13
struct C13 { double bias; double v[]; };
int main(void)
{
    struct C13 *a = malloc(sizeof(struct C13) + 2 * sizeof(double)), *b = malloc(sizeof(struct C13) + 3 * sizeof(double));
    int ok = a != 0 && b != 0 && a != b;
    if (ok) {
        a->bias = 0.5; a->v[0] = 1.25; a->v[1] = -2.5;
        b->bias = -1.5; b->v[0] = 8.0; b->v[1] = 4.0; b->v[2] = 2.0;
        a->v[1] = a->v[1] * 2.0 + a->bias; b->v[2] = b->v[2] + b->bias;
        ok = a->bias == 0.5 && a->v[0] == 1.25 && a->v[1] == -4.5
            && b->bias == -1.5 && b->v[0] == 8.0 && b->v[1] == 4.0 && b->v[2] == 0.5
            && sizeof(struct C13) == 8 && offsetof(struct C13, v) == 8;
    }
    free(a); free(b); return ok ? 0 : 1;
}
#elif BUSTER_CASE == 14
struct C14E { int value; unsigned char tag; };
struct C14 { int count; struct C14E items[]; };
int main(void)
{
    struct C14 *a = malloc(sizeof(struct C14) + 2 * sizeof(struct C14E)), *b = malloc(sizeof(struct C14) + 4 * sizeof(struct C14E));
    int ok = a != 0 && b != 0 && a != b;
    if (ok) {
        a->count = 2; a->items[0].value = 10; a->items[0].tag = 1; a->items[1].value = 20; a->items[1].tag = 2;
        b->count = 4; b->items[0].value = 30; b->items[0].tag = 3; b->items[1].value = 40; b->items[1].tag = 4;
        b->items[2].value = 50; b->items[2].tag = 5; b->items[3].value = 60; b->items[3].tag = 6;
        a->items[1].value += 5; b->items[3].tag = 7;
        ok = a->count == 2 && a->items[0].value == 10 && a->items[0].tag == 1 && a->items[1].value == 25 && a->items[1].tag == 2
            && b->count == 4 && b->items[0].value == 30 && b->items[0].tag == 3 && b->items[1].value == 40 && b->items[1].tag == 4
            && b->items[2].value == 50 && b->items[2].tag == 5 && b->items[3].value == 60 && b->items[3].tag == 7
            && sizeof(struct C14) == 4 && offsetof(struct C14, items) == 4 && sizeof(struct C14E) == 8;
    }
    free(a); free(b); return ok ? 0 : 1;
}
#elif BUSTER_CASE == 15
struct C15Aux { int value; };
struct C15E { int key; struct C15Aux *ptr; };
struct C15 { int count; struct C15E items[]; };
int main(void)
{
    struct C15Aux *aux = malloc(sizeof(struct C15Aux));
    struct C15 *p = malloc(sizeof(struct C15) + 2 * sizeof(struct C15E));
    int ok = aux != 0 && p != 0;
    if (ok) {
        aux->value = 7; p->count = 2; p->items[0].key = 10; p->items[0].ptr = NULL; p->items[1].key = 20; p->items[1].ptr = aux;
        aux->value = 12; p->items[0].ptr = aux; p->items[0].key += 5;
        ok = p->count == 2 && p->items[0].key == 15 && p->items[1].key == 20
            && p->items[0].ptr == aux && p->items[1].ptr == aux && aux->value == 12
            && sizeof(struct C15) == 8 && offsetof(struct C15, items) == 8 && sizeof(struct C15E) == 16;
    }
    free(aux); free(p); return ok ? 0 : 1;
}
#elif BUSTER_CASE == 16
struct C16E { int code; unsigned char tag; };
struct C16 { double lead; unsigned char mark; struct C16E items[]; };
int main(void)
{
    struct C16 *p = malloc(sizeof(struct C16) + 2 * sizeof(struct C16E));
    int ok = p != 0;
    if (ok) {
        p->lead = 2.25; p->mark = 7; p->items[0].code = 100; p->items[0].tag = 1;
        p->items[1].code = 200; p->items[1].tag = 2;
        p->items[1].code = -p->items[1].code; p->items[0].tag = 9;
        ok = p->lead == 2.25 && p->mark == 7 && p->items[0].code == 100 && p->items[0].tag == 9
            && p->items[1].code == -200 && p->items[1].tag == 2
            && sizeof(struct C16) == 16 && offsetof(struct C16, items) == 12 && sizeof(struct C16E) == 8;
    }
    free(p); return ok ? 0 : 1;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
