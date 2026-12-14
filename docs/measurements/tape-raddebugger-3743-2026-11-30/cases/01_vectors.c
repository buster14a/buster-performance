typedef long long v2di __attribute__((__vector_size__(16), __aligned__(16)));
typedef int v4si __attribute__((__vector_size__(16)));
typedef unsigned int v4su __attribute__((__vector_size__(16)));
typedef char v16qi __attribute__((__vector_size__(16)));
typedef signed char v16qs __attribute__((__vector_size__(16)));
typedef unsigned char v16qu __attribute__((__vector_size__(16)));
typedef long long v4di __attribute__((__vector_size__(32), __aligned__(32)));
typedef char v32qi __attribute__((__vector_size__(32)));
typedef long long v8di __attribute__((__vector_size__(64), __aligned__(64)));
typedef char v64qi __attribute__((__vector_size__(64)));
static inline v2di __attribute__((__always_inline__, __nodebug__)) set4(int a, int b, int c, int d) { return (v2di)(v4si){ a, b, c, d }; }
static inline v2di __attribute__((__always_inline__, __nodebug__)) add32(v2di a, v2di b) { return (v2di)((v4su)a + (v4su)b); }
static inline int __attribute__((__always_inline__, __nodebug__)) unused_one(v2di a) { return __builtin_ia32_pmovmskb128((v16qi)a) + 1; }
static inline v4di __attribute__((__always_inline__, __nodebug__)) widen(v2di lo, v2di hi) { return __builtin_shufflevector(lo, hi, 0, 1, 2, 3); }
long run(long x)
{
    v2di a = set4((int)x, 2, 3, 4);
    v2di b = set4(10, 20, 30, (int)(x * 3));
    v2di c = add32(a, b);
    v4si s = (v4si)c;
    long r = s[0] + s[1] * 3 + s[2] * 5 + s[3] * 7;
    v16qi bytes = (v16qi)(v4si){ 0x01020304, 0x05060708, (int)x, -1 };
    v16qi zero = { 0 };
    r += __builtin_ia32_pmovmskb128(bytes == zero) * 11;
    r += __builtin_ia32_pmovmskb128((v16qi)((v16qs)bytes > (v16qs)zero));
    v2di shifted = __builtin_ia32_psllqi128((v2di){ x, 3 }, 4);
    r += shifted[0] + (__builtin_ia32_psrlqi128(shifted, (int)(x & 3)))[1];
    v4si sh = __builtin_ia32_pshufd((v4si)c, 0x1b);
    r += sh[0] - sh[3];
    v16qi rev = __builtin_ia32_pshufb128(bytes, (v16qi){ 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0 });
    r += rev[0] * 13 + rev[15];
    v2di al = (v2di)__builtin_ia32_palignr128((v16qi)a, (v16qi)b, 4);
    r += al[0] ^ al[1];
    v2di m = __builtin_ia32_pmuludq128((v4si)a, (v4si)b);
    r += m[0] + m[1];
    v2di logic = ~a & b | (a ^ b);
    r += logic[0] + logic[1] - (-a)[0];
    v4di w = widen(a, b);
    v4di w2 = (v4di)((v32qi)w + (v32qi)w);
    r += w2[0] + w2[3] + __builtin_ia32_pmovmskb256((v32qi)w2 == (v32qi)w);
    v8di z = { x, 1, 2, 3, 4, 5, 6, 7 };
    v8di z2 = z + z - (v8di){ 1, 1, 1, 1, 1, 1, 1, 1 };
    r += z2[0] + z2[7];
    unsigned long long k = __builtin_ia32_ucmpb512_mask((v64qi)z2, (v64qi)z, 6, -1);
    r += __builtin_popcountll(k);
    return r;
}
