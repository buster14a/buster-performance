#!/usr/bin/env python3
# Synthetic system headers to price each kind of item a header holds, 10,000 of each: function-like #defines (defs),
# static inline functions in the intrinsic headers' style (fns), false #ifdef groups (ifs) and Doxygen comment lines
# (coms); each unit includes one of them from -isystem sys, and e.c is the empty unit. Run in an empty directory.
import os
N = 10000
os.makedirs('sys', exist_ok=True)
with open('sys/defs.h', 'w') as f:
    for i in range(N):
        f.write(f'#define _mm_fake_op{i}(a, b, c) \\\n  ((__m128i)__builtin_ia32_fake{i}((__v4si)(__m128i)(a), \\\n                                 (__v4si)(__m128i)(b), (int)(c)))\n\n')
with open('sys/fns.h', 'w') as f:
    f.write('typedef long long __m128i __attribute__((__vector_size__(16), __aligned__(16)));\n')
    f.write('typedef int __v4si __attribute__((__vector_size__(16)));\n')
    f.write('#define __DEFAULT_FN_ATTRS __attribute__((__always_inline__, __nodebug__, __target__("sse4.1"), __min_vector_width__(128)))\n')
    for i in range(N):
        f.write(f'static __inline__ __m128i __DEFAULT_FN_ATTRS\n_mm_fake_fn{i}(__m128i __a, __m128i __b)\n{{\n  return (__m128i)((__v4si)__a + (__v4si)__b);\n}}\n\n')
    f.write('#undef __DEFAULT_FN_ATTRS\n')
with open('sys/ifs.h', 'w') as f:
    for i in range(N):
        f.write(f'#ifdef __FAKE_FEATURE_{i}__\nextern int __fake_feature_{i};\n#endif\n')
with open('sys/coms.h', 'w') as f:
    for i in range(N):
        f.write(f'/// Computes the fake operation number {i} on two 128-bit vectors of\n///    [4 x i32] and returns the result.\n///\n/// \\headerfile <x86intrin.h>\n///\n')
for name in ['defs', 'fns', 'ifs', 'coms']:
    with open(f'{name}.c', 'w') as f:
        f.write(f'#include <{name}.h>\nlong run(long v)\n{{\n    return v;\n}}\n')
with open('e.c', 'w') as f:
    f.write('long run(long v)\n{\n    return v;\n}\n')
