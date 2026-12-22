int printf(const char*, ...);
typedef int I4 __attribute__((vector_size(16)));
typedef int I4u __attribute__((vector_size(16), aligned(1)));
typedef int I8 __attribute__((vector_size(32)));
typedef int I8u __attribute__((vector_size(32), aligned(1)));
void show(int x);
int plain(const int*, const char*, const char* const*, int);
int plain(const int* restrict p, const char* const s, const char* const* const q, const int x);
int plain(const int* const, const char*, const char* const* restrict, int);
int mixed(const int* restrict, I4, const char*, I8, const int* restrict, const char* const*);
int mixed(const int* restrict p, const I4 v, const char* const s, const I8 w, const int* restrict q, const char* const* t);
int many(const int*, I4, I4, I4, I4, I4, I4, I4, I4, I4, I4, int, int, int, int, int, I8, int, I8);
I4 returns(I4, const int* restrict, const char* const*);
I4 returns(const I4 v, const int* restrict p, const char* const* const q);
static inline I4 inside(I4 v, const int* restrict p, const char* const* q) { (v)[*p & 3] += (*q)[1]; return v * v; }
#define KIND(f) _Generic(&f, int (*)(const int*, const char*, const char* const*, int): 1, int (*)(const int*, const char*, char* const*, int): 2, \
    int (*)(const int* restrict, I4, const char*, I8, const int* restrict, const char* const*): 3, I4 (*)(I4, int* restrict, const char* const*): 4, \
    I4 (*)(I4, const int* restrict, const char* const*): 5, default: 6)
