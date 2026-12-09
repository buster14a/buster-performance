// A zero-width bit-field in a packed struct: clang and the full pipeline still align the next member to the
// zero-width field's type (packed doesn't apply to it); the tape path only ends the current byte.
#include <stdio.h>
struct __attribute__((packed)) S1 { char c; unsigned : 0; char d; };
struct __attribute__((packed)) S2 { char c; long : 0; char d; };
struct __attribute__((packed)) S0 { long m0; unsigned m1_0 : 16; unsigned : 0; unsigned m1_2 : 17; int m2; };
struct S3 { char c; long : 0; char d; };
int main(void)
{
    printf("%zu %zu %zu %zu\n", sizeof(struct S1), sizeof(struct S2), sizeof(struct S0), sizeof(struct S3));
    printf("%zu %zu %zu\n", __builtin_offsetof(struct S1, d), __builtin_offsetof(struct S2, d), __builtin_offsetof(struct S3, d));
    return sizeof(struct S1) != 5;
}
