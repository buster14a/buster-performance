// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C23 <stdckdint.h> checked integer arithmetic controls (#6739), selected by -DBUSTER_CASE=1..16.
#include <limits.h>
#include <stdckdint.h>
#include <stdint.h>

#if BUSTER_CASE == 1
int main(void)
{
    int8_t a = 7, s = 7, m = 7;
    const int oa = ckd_add(&a, (int8_t)INT8_MAX, (int8_t)1);
    const int os = ckd_sub(&s, (int8_t)INT8_MIN, (int8_t)1);
    const int om = ckd_mul(&m, (int8_t)INT8_MIN, (int8_t)-1);
    return (oa != 1) | (os != 1) | (om != 1) | (a != INT8_MIN) | (s != INT8_MAX) | (m != INT8_MIN);
}
#elif BUSTER_CASE == 2
int main(void)
{
    uint8_t a = 7, s = 7, m = 7;
    const int oa = ckd_add(&a, (uint8_t)UINT8_MAX, (uint8_t)1);
    const int os = ckd_sub(&s, (uint8_t)0, (uint8_t)1);
    const int om = ckd_mul(&m, (uint8_t)UINT8_MAX, (uint8_t)2);
    return (oa != 1) | (os != 1) | (om != 1) | (a != 0) | (s != UINT8_MAX) | (m != UINT8_MAX - 1);
}
#elif BUSTER_CASE == 3
int main(void)
{
    int16_t a = 7, s = 7, m = 7;
    const int oa = ckd_add(&a, (int16_t)INT16_MAX, (int16_t)1);
    const int os = ckd_sub(&s, (int16_t)INT16_MIN, (int16_t)1);
    const int om = ckd_mul(&m, (int16_t)INT16_MAX, (int16_t)2);
    return (oa != 1) | (os != 1) | (om != 1) | (a != INT16_MIN) | (s != INT16_MAX) | (m != -2);
}
#elif BUSTER_CASE == 4
int main(void)
{
    uint16_t a = 7, s = 7, m = 7;
    const int oa = ckd_add(&a, (uint16_t)UINT16_MAX, (uint16_t)1);
    const int os = ckd_sub(&s, (uint16_t)0, (uint16_t)1);
    const int om = ckd_mul(&m, (uint16_t)UINT16_MAX, (uint16_t)2);
    return (oa != 1) | (os != 1) | (om != 1) | (a != 0) | (s != UINT16_MAX) | (m != UINT16_MAX - 1);
}
#elif BUSTER_CASE == 5
int main(void)
{
    int32_t a = 7, s = 7, m = 7;
    const int oa = ckd_add(&a, (int32_t)INT32_MAX, (int32_t)1);
    const int os = ckd_sub(&s, (int32_t)INT32_MIN, (int32_t)1);
    const int om = ckd_mul(&m, (int32_t)INT32_MAX, (int32_t)2);
    return (oa != 1) | (os != 1) | (om != 1) | (a != INT32_MIN) | (s != INT32_MAX) | (m != -2);
}
#elif BUSTER_CASE == 6
int main(void)
{
    uint32_t a = 7, s = 7, m = 7;
    const int oa = ckd_add(&a, (uint32_t)UINT32_MAX, (uint32_t)1);
    const int os = ckd_sub(&s, (uint32_t)0, (uint32_t)1);
    const int om = ckd_mul(&m, (uint32_t)UINT32_MAX, (uint32_t)2);
    return (oa != 1) | (os != 1) | (om != 1) | (a != 0) | (s != UINT32_MAX) | (m != UINT32_MAX - 1);
}
#elif BUSTER_CASE == 7
int main(void)
{
    int64_t a = 7, s = 7, m = 7;
    const int oa = ckd_add(&a, (int64_t)INT64_MAX, (int64_t)1);
    const int os = ckd_sub(&s, (int64_t)INT64_MIN, (int64_t)1);
    const int om = ckd_mul(&m, (int64_t)INT64_MAX, (int64_t)2);
    return (oa != 1) | (os != 1) | (om != 1) | (a != INT64_MIN) | (s != INT64_MAX) | (m != -2);
}
#elif BUSTER_CASE == 8
int main(void)
{
    uint64_t a = 7, s = 7, m = 7;
    const int oa = ckd_add(&a, (uint64_t)UINT64_MAX, (uint64_t)1);
    const int os = ckd_sub(&s, (uint64_t)0, (uint64_t)1);
    const int om = ckd_mul(&m, (uint64_t)UINT64_MAX, (uint64_t)2);
    return (oa != 1) | (os != 1) | (om != 1) | (a != 0) | (s != UINT64_MAX) | (m != UINT64_MAX - 1);
}
#elif BUSTER_CASE == 9
int main(void)
{
    int8_t a = 7;
    int16_t s = 7;
    int32_t m = 7;
    const int oa = ckd_add(&a, (int8_t)INT8_MIN, (int8_t)INT8_MAX);
    const int os = ckd_sub(&s, (int16_t)INT16_MIN, (int16_t)INT16_MIN);
    const int om = ckd_mul(&m, (int32_t)-3, (int32_t)700000000);
    return (oa != 0) | (os != 0) | (om != 0) | (a != -1) | (s != 0) | (m != -2100000000);
}
#elif BUSTER_CASE == 10
int main(void)
{
    uint8_t a = 7;
    uint16_t s = 7;
    uint32_t m = 7;
    const int oa = ckd_add(&a, (uint8_t)200, (uint8_t)55);
    const int os = ckd_sub(&s, (uint16_t)UINT16_MAX, (uint16_t)UINT16_MAX);
    const int om = ckd_mul(&m, (uint32_t)65535, (uint32_t)65537);
    return (oa != 0) | (os != 0) | (om != 0) | (a != 255) | (s != 0) | (m != UINT32_MAX);
}
#elif BUSTER_CASE == 11
int main(void)
{
    int64_t a = 7, s = 7;
    uint64_t m = 7;
    const int oa = ckd_add(&a, (int64_t)INT64_MIN, (int64_t)1);
    const int os = ckd_sub(&s, (int64_t)INT64_MAX, (int64_t)-1);
    const int om = ckd_mul(&m, (uint64_t)UINT64_MAX, (uint64_t)1);
    return (oa != 0) | (os != 1) | (om != 0) | (a != INT64_MIN + 1) | (s != INT64_MIN) | (m != UINT64_MAX);
}
#elif BUSTER_CASE == 12
int main(void)
{
    uint32_t p = 7;
    int64_t i = 7;
    uint64_t w = 7;
    const int op = ckd_add(&p, (int32_t)-1, (uint32_t)1);
    const int oi = ckd_add(&i, (uint64_t)1, (int64_t)INT64_MAX);
    const int ow = ckd_add(&w, (int64_t)-1, (uint64_t)0);
    return (op != 0) | (oi != 1) | (ow != 1) | (p != 0) | (i != INT64_MIN) | (w != UINT64_MAX);
}
#elif BUSTER_CASE == 13
int main(void)
{
    uint32_t p = 7;
    uint64_t q = 7;
    int64_t i = 7;
    const int op = ckd_sub(&p, (int32_t)-1, (uint32_t)1);
    const int oq = ckd_sub(&q, (uint64_t)0, (int64_t)-1);
    const int oi = ckd_sub(&i, (uint64_t)UINT64_MAX, (int64_t)-1);
    return (op != 1) | (oq != 0) | (oi != 1) | (p != UINT32_MAX - 1) | (q != 1) | (i != 0);
}
#elif BUSTER_CASE == 14
int main(void)
{
    int32_t p = 7;
    uint32_t q = 7;
    int64_t i = 7;
    const int op = ckd_mul(&p, (int32_t)-2, (uint32_t)3);
    const int oq = ckd_mul(&q, (uint32_t)2, (int32_t)-1);
    const int oi = ckd_mul(&i, (uint64_t)2, (int64_t)INT64_MIN);
    return (op != 0) | (oq != 1) | (oi != 1) | (p != -6) | (q != UINT32_MAX - 1) | (i != 0);
}
#elif BUSTER_CASE == 15
int main(void)
{
    int64_t a = 7, s = 7, m = 7;
    uint64_t u = 7;
    const int oa = ckd_add(&a, (int64_t)INT64_MAX, (int64_t)-INT64_MAX);
    const int os = ckd_sub(&s, (int64_t)INT64_MIN, (int64_t)INT64_MIN);
    const int om = ckd_mul(&m, (int64_t)INT64_MIN, (int64_t)0);
    const int ou = ckd_add(&u, (uint64_t)UINT64_MAX, (int64_t)-1);
    return (oa != 0) | (os != 0) | (om != 0) | (ou != 0) | (a != 0) | (s != 0) | (m != 0) | (u != UINT64_MAX - 1);
}
#elif BUSTER_CASE == 16
#define BUSTER_TAKE(pointer, count) ((*(count) += 1), (pointer))
int main(void)
{
    int a = 7, s = 7, m = 7;
    unsigned na = 0, ns = 0, nm = 0;
    const int oa = ckd_add(BUSTER_TAKE(&a, &na), (int)INT_MAX, (int)1);
    const int os = ckd_sub(BUSTER_TAKE(&s, &ns), (int)INT_MIN, (int)0);
    const int om = ckd_mul(BUSTER_TAKE(&m, &nm), (int)INT_MAX, (int)2);
    return (na != 1) | (ns != 1) | (nm != 1) | (oa != 1) | (os != 0) | (om != 1) | (a != INT_MIN) | (s != INT_MIN) | (m != -2);
}
#else
#error "BUSTER_CASE must select 1..16"
#endif
