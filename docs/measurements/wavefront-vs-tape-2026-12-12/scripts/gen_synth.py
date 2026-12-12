#!/usr/bin/env python3
"""Generate clean, deterministic, verifiable C17 synthetic stress benchmarks
for comparing buster tape vs wavefront-engine."""

import os
import sys

def write_file(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)

def gen_empty_500(base_dir):
    d = os.path.join(base_dir, "syn_empty_500")
    os.makedirs(d, exist_ok=True)
    for i in range(500):
        # Strictly valid ISO C empty-ish TU (one typedef avoids -Wpedantic empty TU warning)
        write_file(os.path.join(d, f"e_{i:04d}.c"), f"typedef int syn_empty_{i};\n")

def gen_dense_arith(base_dir, target_bytes=8_000_000):
    parts = [
        "typedef unsigned int u32;\n"
        "typedef long long i64;\n"
        "typedef unsigned long long u64;\n"
        "struct Rec { int a; int b; int c; int d; int *arr; };\n"
        "static int leaf_mix(int x, int y, int z) {\n"
        "    int r = (x * 33 + y) ^ (z << 3);\n"
        "    if (r < 0) r = -r + 17;\n"
        "    return r ^ (r >> 7);\n"
        "}\n"
    ]
    cur = sum(len(p) for p in parts)
    fn = 0
    while cur + 1500 < target_bytes:
        k0 = (fn * 7 + 3) & 31
        k1 = (fn * 13 + 5) & 63
        k2 = (fn * 17 + 1) & 15
        chunk = (
            f"int dense_fn_{fn}(struct Rec *r, int n, int s) {{\n"
            f"    int a = s + r->a * {k0 + 1} - r->b;\n"
            f"    int b = r->c ^ (r->d + {k1 + 1});\n"
            f"    int c = a + b + {k2 + 1};\n"
            f"    for (int i = 0; i < n; i += 1) {{\n"
            f"        int v = r->arr[i & 15];\n"
            f"        int t = ((v + a) ^ (i * {k2 + 3} + {k1 + 1})) + (b >> 2);\n"
            f"        switch (t & 7) {{\n"
            f"            case 0: a = a + t - (v & 255); break;\n"
            f"            case 1: a = (a ^ t) + (v << 2); break;\n"
            f"            case 2: b = b + (t >> 1) - i; break;\n"
            f"            case 3: c = (c ^ b) + (a & 1023); break;\n"
            f"            case 4: a = a - (t & 511) + c; break;\n"
            f"            case 5: b = (b + v) ^ (t + {k0 + 5}); break;\n"
            f"            case 6: c = c + ((a ^ v) >> 3); break;\n"
            f"            default: a = a + b - c + v; break;\n"
            f"        }}\n"
            f"        if ((a & 15) == 7 && b > 0) {{ a ^= b; }} else {{ c += (a & 63); }}\n"
            f"    }}\n"
            f"    int m = leaf_mix(a, b, c + {k0});\n"
            f"    r->a = (r->a ^ m) & 0x7fffffff;\n"
            f"    return a + b + c + m;\n"
            f"}}\n"
        )
        parts.append(chunk)
        cur += len(chunk)
        fn += 1

    calls = [f"    acc ^= dense_fn_{i}(&r, 12, acc + {i + 1});\n" for i in range(min(16, fn))]
    if fn > 20:
        calls += [f"    acc += dense_fn_{i}(&r, 8, acc);\n" for i in range(fn - 4, fn)]
    parts.append(
        "int syn_verify(void) {\n"
        "    int buf[16];\n"
        "    for (int i = 0; i < 16; i += 1) buf[i] = i * 29 + 11;\n"
        "    struct Rec r = { 13, 27, 41, 59, buf };\n"
        "    int acc = 0;\n"
        + "".join(calls) +
        "    return acc ^ r.a;\n"
        "}\n"
    )
    out = os.path.join(base_dir, "syn_dense_arith.c")
    write_file(out, "".join(parts))
    return out, os.path.getsize(out), fn

def gen_comments_ifdef(base_dir, target_bytes=10_000_000):
    parts = [
        "/* Heavy block comments, Doxygen line comments, and #if 0 skipped regions */\n"
        "#define SYN_ACTIVE 1\n"
        "static int c_helper(int a, int b) { return (a * 17 + b) ^ (a >> 2); }\n"
    ]
    cur = sum(len(p) for p in parts)
    fn = 0
    while cur + 4096 < target_bytes:
        chunk = (
            f"/******************************************************************************\n"
            f"** Module subsystem block comment #{fn}: describes invariants, locking order,\n"
            f"** buffer ownership, alignment requirements, and error-propagation semantics\n"
            f"** across storage, indexing, query planning, and serialization boundaries.\n"
            f"** Extra documentation prose to model real C headers and amalgamations.\n"
            f"** Line 1: deterministic wraparound arithmetic preserves cross-compiler parity.\n"
            f"** Line 2: zero undefined behavior under -fwrapv and AddressSanitizer.\n"
            f"** Line 3: no external includes required for standalone compilation testing.\n"
            f"******************************************************************************/\n"
            f"/// \\brief Doxygen line comment alpha for helper #{fn} with parameter notes.\n"
            f"/// \\param x Primary accumulator word passed into the folding kernel.\n"
            f"/// \\param y Secondary salt value mixed with shifted accumulator bits.\n"
            f"/// \\return Folded 32-bit checksum suitable for cross-oracle verification.\n"
            f"/// \\note Additional doxygen commentary matching immintrin.h style headers.\n"
            f"/// \\see c_helper and adjacent subsystem documentation blocks.\n"
            f"#if 0\n"
            f"/* Skipped legacy debug and cross-platform fallback implementation #{fn} */\n"
            f"static int skipped_debug_path_{fn}(int x, int y, int z) {{\n"
            f"    int acc = x + y * 31 + z * 17;\n"
            f"    for (int i = 0; i < 32; i += 1) {{\n"
            f"        acc = (acc ^ (i * 19 + 7)) + ((acc << 3) - (y & 255));\n"
            f"        if ((acc & 7) == 3) {{ acc -= 99; }} else {{ acc += 41; }}\n"
            f"    }}\n"
            f"    return acc ^ 0x12345678;\n"
            f"}}\n"
            f"static const char skipped_msg_{fn}[] = \"inactive diagnostic payload string #{fn}\";\n"
            f"#elif defined(SYN_NEVER_SET_MACRO)\n"
            f"int also_skipped_{fn}(void) {{ return {fn}; }}\n"
            f"#endif\n"
            f"int com_fn_{fn}(int x, int y) {{\n"
            f"    int t = c_helper(x + {(fn * 5) & 63}, y ^ {(fn * 11) & 127});\n"
            f"    if (t & 1) {{ t = (t + x) ^ {(fn * 3 + 1) & 255}; }} else {{ t = (t - y) + {(fn * 7 + 2) & 255}; }}\n"
            f"    return t + (x >> 1);\n"
            f"}}\n\n"
        )
        parts.append(chunk)
        cur += len(chunk)
        fn += 1

    calls = [f"    s = (s * 3 + com_fn_{i}(s, {i + 7})) ^ {i};\n" for i in range(min(32, fn))]
    if fn > 40:
        calls += [f"    s += com_fn_{i}(s, {i});\n" for i in range(fn - 8, fn)]
    parts.append("int syn_verify(void) {\n    int s = 12345;\n" + "".join(calls) + "    return s;\n}\n")
    out = os.path.join(base_dir, "syn_comments_ifdef.c")
    write_file(out, "".join(parts))
    return out, os.path.getsize(out), fn

def gen_macros_heavy(base_dir, target_bytes=3_000_000):
    parts = [
        "#define M_CAT2(a, b) a##b\n"
        "#define M_CAT(a, b) M_CAT2(a, b)\n"
        "#define M_STR2(x) #x\n"
        "#define M_STR(x) M_STR2(x)\n"
        "#define M_MASK 0x7ff\n"
        "#define M_BIAS 137\n"
        "#define M_STEP(acc, v, k) (((acc) ^ ((v) + (k))) + (((v) & M_MASK) << 1) - M_BIAS)\n"
        "#define M_PAIR(a, b) M_STEP(a, b, 19) + M_STEP(b, a, 37)\n"
        "#define M_QUAD(x, y, z, w) (M_PAIR(x, y) ^ M_PAIR(z, w))\n"
        "#define M_OPT(x) , x\n"
        "#define M_ROW(id, a, b, c) { id M_OPT(a) M_OPT(b) M_OPT(c) }\n"
        "#define M_DEF_OP(name, k1, k2) \\\n"
        "    static int M_CAT(op_, name)(int x, int y) { \\\n"
        "        int r = M_QUAD(x, y, (x + (k1)), (y ^ (k2))); \\\n"
        "        return M_STEP(r, x, k1) ^ M_STEP(y, r, k2); \\\n"
        "    }\n"
        "struct MacRow { int id; int a; int b; int c; };\n"
        "#define XLIST_BATCH(X, base) \\\n"
        "    X(base##_0, 1, 2, 3) X(base##_1, 4, 5, 6) X(base##_2, 7, 8, 9) X(base##_3, 10, 11, 12) \\\n"
        "    X(base##_4, 13, 14, 15) X(base##_5, 16, 17, 18) X(base##_6, 19, 20, 21) X(base##_7, 22, 23, 24)\n"
    ]
    cur = sum(len(p) for p in parts)
    blk = 0
    while cur + 2000 < target_bytes:
        # Mix X-macro function/constant expansion + dense Zydis-style M_OPT(x) table rows
        rows = ",\n    ".join(
            f"M_ROW({(blk * 32 + j)}, {(blk + j * 3) & 255}, {(blk * 5 + j) & 255}, {(j * 7 + 1) & 255})"
            for j in range(32)
        )
        enum_part = ""
        if blk < 256:
            enum_part = (
                f"#define DO_ENUM(n, a, b, c) M_CAT(E_, n) = (a) + (b) * 3 + (c),\n"
                f"enum M_CAT(EnumBlk_, {blk}) {{ XLIST_BATCH(DO_ENUM, b{blk}) M_CAT(E_END_, {blk}) }};\n"
                f"#undef DO_ENUM\n"
            )
            e_ref = f"M_CAT(E_b{blk}, _5)"
        else:
            e_ref = f"M_CAT(E_b{blk & 255}, _5)"
        chunk = (
            enum_part +
            f"#define DO_FN(n, a, b, c) M_DEF_OP(n, a, (b) + (c))\n"
            f"XLIST_BATCH(DO_FN, b{blk})\n"
            f"#undef DO_FN\n"
            f"static const struct MacRow mac_tbl_{blk}[32] = {{\n    {rows}\n}};\n"
            f"int mac_run_{blk}(int x, int y) {{\n"
            f"    int s = M_QUAD(x, y, mac_tbl_{blk}[x & 31].a, mac_tbl_{blk}[y & 31].b);\n"
            f"    s ^= op_b{blk}_0(s, y) + op_b{blk}_3(x, s) + op_b{blk}_7(s, {e_ref});\n"
            f"    return M_STEP(s, mac_tbl_{blk}[(x + y) & 31].c, {(blk * 13) & 255});\n"
            f"}}\n"
        )
        parts.append(chunk)
        cur += len(chunk)
        blk += 1

    calls = [f"    acc ^= mac_run_{i}(acc + {i}, {i * 3 + 5});\n" for i in range(min(24, blk))]
    if blk > 30:
        calls += [f"    acc += mac_run_{i}(acc, {i});\n" for i in range(blk - 6, blk)]
    parts.append("int syn_verify(void) {\n    int acc = 42;\n" + "".join(calls) + "    return acc;\n}\n")
    out = os.path.join(base_dir, "syn_macros_heavy.c")
    write_file(out, "".join(parts))
    return out, os.path.getsize(out), blk

def gen_tables_init(base_dir, target_bytes=10_000_000):
    parts = [
        "typedef unsigned char u8;\n"
        "typedef unsigned short u16;\n"
        "typedef unsigned int u32;\n"
        "struct BitRow {\n"
        "    u32 opcode : 10;\n"
        "    u32 flags  : 6;\n"
        "    u32 reg_a  : 5;\n"
        "    u32 reg_b  : 5;\n"
        "    u32 mode   : 6;\n"
        "    u16 imm;\n"
        "    u8  len;\n"
        "    u8  cat;\n"
        "};\n"
    ]
    cur = sum(len(p) for p in parts)
    # Half: hex byte arrays (~5 MB of source -> ~850 KB raw bytes, like RAD assets)
    arr_idx = 0
    half = target_bytes // 2
    while cur + 4096 < half:
        lines = []
        for row in range(64):
            base = (arr_idx * 64 + row) & 255
            vals = ",".join(f"0x{((base + c * 17) & 255):02x}" for c in range(16))
            lines.append("    " + vals + ",")
        chunk = f"static const u8 blob_{arr_idx}[1024] = {{\n" + "\n".join(lines) + "\n};\n"
        parts.append(chunk)
        cur += len(chunk)
        arr_idx += 1

    # Half: Zydis-style static struct-of-bitfields tables (~5 MB of source)
    tbl_idx = 0
    while cur + 4096 < target_bytes:
        rows = []
        for r in range(128):
            v = tbl_idx * 128 + r
            rows.append(
                f"    {{ {v & 1023}, {(v * 3) & 63}, {(v * 5) & 31}, {(v * 7) & 31}, "
                f"{(v * 11) & 63}, {(v * 13) & 65535}, {(v * 17) & 255}, {(v * 19) & 255} }},"
            )
        chunk = f"static const struct BitRow bit_tbl_{tbl_idx}[128] = {{\n" + "\n".join(rows) + "\n};\n"
        parts.append(chunk)
        cur += len(chunk)
        tbl_idx += 1

    body = ["int syn_verify(void) {\n    unsigned int h = 2166136261u;\n"]
    for i in range(min(32, arr_idx)):
        body.append(f"    h = (h ^ blob_{i}[{(i * 29) & 1023}]) * 16777619u;\n")
    if arr_idx > 32:
        body.append(f"    h = (h ^ blob_{arr_idx - 1}[511]) * 16777619u;\n")
    for i in range(min(32, tbl_idx)):
        body.append(
            f"    h = (h ^ bit_tbl_{i}[{(i * 7) & 127}].opcode ^ bit_tbl_{i}[{(i * 11) & 127}].imm "
            f"^ bit_tbl_{i}[{(i * 13) & 127}].flags ^ bit_tbl_{i}[{(i * 19) & 127}].cat) * 16777619u;\n"
        )
    if tbl_idx > 32:
        body.append(f"    h = (h ^ bit_tbl_{tbl_idx - 1}[127].opcode ^ bit_tbl_{tbl_idx - 1}[127].imm) * 16777619u;\n")
    body.append("    return (int)h;\n}\n")
    parts.append("".join(body))
    out = os.path.join(base_dir, "syn_tables_init.c")
    write_file(out, "".join(parts))
    return out, os.path.getsize(out), (arr_idx, tbl_idx)

def gen_fp_struct_abi(base_dir, target_bytes=2_000_000):
    parts = [
        "typedef long long i64;\n"
        "typedef unsigned long long u64;\n"
        "struct Pair16 { i64 x; i64 y; };\n"
        "struct Big32 { i64 a; i64 b; double d; int tag; int pad; };\n"
        "static struct Pair16 make_pair(i64 a, i64 b) {\n"
        "    struct Pair16 p = { a + b, a - b };\n"
        "    return p;\n"
        "}\n"
        "static struct Big32 make_big(i64 a, i64 b, double d, int t) {\n"
        "    struct Big32 r = { a, b, d, t, (int)(a ^ b) };\n"
        "    return r;\n"
        "}\n"
        "static double mix8(int a, int b, int c, int d, int e, int f, int g, int h, double x, double y) {\n"
        "    double s = (double)(a + b - c + d) * 0.25 + (double)(e - f + g + h) * 0.5;\n"
        "    return (s + x) * 1.125 - y * 0.75;\n"
        "}\n"
    ]
    cur = sum(len(p) for p in parts)
    fn = 0
    while cur + 1500 < target_bytes:
        k = (fn % 17) + 1
        chunk = (
            f"int fp_fn_{fn}(double x, double y, i64 seed) {{\n"
            f"    double a = x * {(k * 0.125 + 1.0):.3f} + y * 0.5;\n"
            f"    double b = y * 0.75 - x * 0.25 + (double){k};\n"
            f"    float fa = (float)a + (float)b * 0.5f;\n"
            f"    struct Pair16 p = make_pair(seed + {k}, seed ^ {(fn * 19) & 1023});\n"
            f"    struct Big32 bg = make_big(p.x, p.y, a + b, {k});\n"
            f"    double m = mix8((int)p.x, (int)p.y, bg.tag, bg.pad, {k}, {k + 1}, {k + 2}, {k + 3}, bg.d, (double)fa);\n"
            f"    int cond = (a > b && m > -10000.0) || (p.x < p.y && bg.tag != 0);\n"
            f"    i64 acc = cond ? (p.x + bg.a + (i64)m) : (p.y - bg.b + (i64)fa);\n"
            f"    for (int i = 0; i < 4; i += 1) {{\n"
            f"        a = a * 0.5 + (double)(i + {k});\n"
            f"        acc = (acc * 3 + (i64)a) ^ (u64)(bg.pad + i);\n"
            f"    }}\n"
            f"    return (int)(acc ^ (acc >> 32));\n"
            f"}}\n"
        )
        parts.append(chunk)
        cur += len(chunk)
        fn += 1

    calls = [f"    h ^= fp_fn_{i}(1.5 + {i} * 0.25, -0.75 + {i} * 0.125, h + {i});\n" for i in range(min(24, fn))]
    if fn > 30:
        calls += [f"    h += fp_fn_{i}(2.25, 1.5, h);\n" for i in range(fn - 6, fn)]
    parts.append("int syn_verify(void) {\n    int h = 777;\n" + "".join(calls) + "    return h;\n}\n")
    out = os.path.join(base_dir, "syn_fp_struct_abi.c")
    write_file(out, "".join(parts))
    return out, os.path.getsize(out), fn

def gen_headers_200(base_dir):
    d = os.path.join(base_dir, "syn_headers_200")
    inc = os.path.join(d, "inc")
    os.makedirs(inc, exist_ok=True)

    # Create a realistic 3-level header hierarchy totaling ~260 KB
    h1 = ["#ifndef SYN_CORE_H\n#define SYN_CORE_H\n"]
    h1.append("typedef unsigned char u8;\ntypedef unsigned short u16;\ntypedef unsigned int u32;\ntypedef unsigned long long u64;\n")
    for i in range(600):
        h1.append(f"#define SYN_CONST_{i} ({(i * 13 + 7) & 4095})\n")
    for i in range(200):
        h1.append(f"#define SYN_CALC_{i}(x, y) (((x) + SYN_CONST_{i}) ^ ((y) * {((i % 7) + 1)}))\n")
    h1.append("#endif\n")
    write_file(os.path.join(inc, "syn_core.h"), "".join(h1))

    h2 = ["#ifndef SYN_TYPES_H\n#define SYN_TYPES_H\n#include \"syn_core.h\"\n"]
    for i in range(180):
        h2.append(
            f"typedef enum SynKind_{i} {{ SK_{i}_A = {i}, SK_{i}_B = {i + 1}, SK_{i}_C = {i + 2} }} SynKind_{i};\n"
            f"typedef struct SynObj_{i} {{\n"
            f"    u32 id; u32 flags; u64 hash; int x; int y; const char *name;\n"
            f"    SynKind_{i} kind; u16 len; u16 cap;\n"
            f"}} SynObj_{i};\n"
        )
    h2.append("#endif\n")
    write_file(os.path.join(inc, "syn_types.h"), "".join(h2))

    h3 = ["#ifndef SYN_API_H\n#define SYN_API_H\n#include \"syn_types.h\"\n"]
    for i in range(500):
        h3.append(f"extern int syn_api_fn_{i}(const SynObj_{i % 180} *obj, u32 mask, int delta);\n")
    for i in range(40):
        h3.append(
            f"static inline int syn_inl_{i}(const SynObj_{i} *o, int v) {{\n"
            f"    return (int)(o->id + o->flags) + SYN_CALC_{i}(v, o->x);\n"
            f"}}\n"
        )
    h3.append("#endif\n")
    write_file(os.path.join(inc, "syn_api.h"), "".join(h3))

    for i in range(200):
        t = i % 180
        inl = i % 40
        src = (
            f"#include \"syn_api.h\"\n"
            f"int syn_unit_{i}(int x, int y) {{\n"
            f"    SynObj_{t} o = {{ {i + 1}u, {(i * 3) & 255}u, {i * 17 + 5}ull, x, y, \"u{i}\", SK_{t}_B, 16u, 32u }};\n"
            f"    SynObj_{inl} p = {{ {i + 2}u, 7u, 99ull, y, x, \"p{i}\", SK_{inl}_A, 8u, 16u }};\n"
            f"    int r = SYN_CALC_{i}(o.x, o.y) + syn_inl_{inl}(&p, x + y);\n"
            f"    if (r & 1) r ^= (int)o.id + (int)o.flags;\n"
            f"    return r + SYN_CONST_{(i * 3) % 600};\n"
            f"}}\n"
        )
        write_file(os.path.join(d, f"u_{i:03d}.c"), src)

    hdr_bytes = sum(os.path.getsize(os.path.join(inc, f)) for f in ("syn_core.h", "syn_types.h", "syn_api.h"))
    return d, hdr_bytes

def main():
    base_dir = sys.argv[1]
    os.makedirs(base_dir, exist_ok=True)
    gen_empty_500(base_dir)
    print("syn_empty_500: 500 files")
    p, sz, n = gen_dense_arith(base_dir)
    print(f"syn_dense_arith.c: {sz} bytes, {n} funcs")
    p, sz, n = gen_comments_ifdef(base_dir)
    print(f"syn_comments_ifdef.c: {sz} bytes, {n} funcs")
    p, sz, n = gen_macros_heavy(base_dir)
    print(f"syn_macros_heavy.c: {sz} bytes, {n} blocks")
    p, sz, n = gen_tables_init(base_dir)
    print(f"syn_tables_init.c: {sz} bytes, arrays/tables={n}")
    p, sz, n = gen_fp_struct_abi(base_dir)
    print(f"syn_fp_struct_abi.c: {sz} bytes, {n} funcs")
    d, hsz = gen_headers_200(base_dir)
    print(f"syn_headers_200: 200 files, shared headers={hsz} bytes ({hsz*200/1e6:.2f} MB included)")

if __name__ == "__main__":
    main()
