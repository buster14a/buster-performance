"""Reproduce the local checks for buster#4964. No downloads or timings.

Use Python 3.10+ and Clang with -march=znver5 support. Pass --performance
with a checkout of buster14a/buster-performance at 5c6f598540ad3ae6ce7d526fdede07736588001c
to include the historical 9700X analysis and the actual #2743 kernels.
"""
import argparse
import csv
import hashlib
import lzma
from pathlib import Path
import re
import statistics
import subprocess
import tempfile

PROBES = r'''#include <immintrin.h>
#include <stddef.h>
#include <stdint.h>
unsigned victim(__m512i next, __mmask16 eligible) {
    unsigned v = _mm512_mask_reduce_max_epu32(eligible, next);
    __mmask16 wins = _mm512_mask_cmpeq_epu32_mask(eligible, next, _mm512_set1_epi32(v));
    return _tzcnt_u32(wins);
}
size_t compact(int * out, const int * in, size_t n) {
    size_t k = 0;
    for (size_t i = 0; i < n; ++i)
        if (in[i] > 0) out[k++] = in[i];
    return k;
}
void bitrev(uint8_t * out, const uint8_t * in, size_t n) {
    for (size_t i = 0; i < n; ++i) {
        uint8_t x = in[i];
        x = (uint8_t)((x & 0x55) << 1 | (x & 0xaa) >> 1);
        x = (uint8_t)((x & 0x33) << 2 | (x & 0xcc) >> 2);
        out[i] = (uint8_t)(x << 4 | x >> 4);
    }
}
unsigned bits(unsigned x) {
    unsigned n = 0;
    while (x) { x &= x-1; n++; }
    return n;
}
'''
ROUNDING = r'''#include <math.h>
#include <stdio.h>
int main(void)
{
    volatile float a = 1.0f + 0x1p-23f;
    volatile float b = 1.0f - 0x1p-23f;
    volatile float c = -1.0f;
    volatile float product = a * b;
    float separate = product + c;
    float fused = fmaf(a, b, c);
    printf("separate=%a fused=%a\n", (double)separate, (double)fused);
    return separate != 0.0f || fused != -0x1p-46f;
}
'''

CENSUS = 'tier1-instruments-4400-2026-12-07'
SUITE = 'tier1-array-loops-2743-2026-11-14/src'
TIMES = 'tier1-default-2026-12-01/kernels.tsv'
BLOBS = {
    f'{CENSUS}/census-sqlite-functions.txt.xz': '197669f0d679071a42e633a74d8fe8eca6d7c032',
    f'{CENSUS}/function-work-inline.txt.xz': 'c7ea37232e5c1023d06a6c8af7d8dbddf06a892f',
    f'{CENSUS}/function-work-noinline.txt.xz': '2e02b2deffd6f9b120d40e36af7b262c34c8cd6b',
    f'{SUITE}/kernels.c': 'c1c22c148bf7778965aa89c4cec972395b5c8ae7',
    f'{SUITE}/kernels.h': 'b7b442e797c854fd85690800cf69b5a97f6a4e93',
    f'{SUITE}/harness.c': '0f115a569316dd3c84bff4c412b51334d370b12c',
    TIMES: '2d3b708085a37e1d32a8fa852510eb3faa842c45',
}


def verify_input(root):
    for path, digest in BLOBS.items():
        data = (root / path).read_bytes()
        header = f'blob {len(data)}\0'.encode()
        if hashlib.sha1(header + data).hexdigest() != digest:
            raise ValueError(f'Input differs from cited snapshot: {path}')


def records(path, kind):
    result = {}
    with lzma.open(path, 'rt') as f:
        for line in f:
            k, *fields = line.rstrip().split('\t')
            if k != kind:
                continue
            row = dict(v.split('=', 1) for v in fields)
            name = row.pop('name')
            if name in result:
                raise ValueError(f'Duplicate function {name}')
            result[name] = {k: int(v) if v.isdigit() else v for k, v in row.items()}
    assert len(result) == 2602
    return result


def sqlite_counts(root):
    base = root / CENSUS
    s = records(base / 'census-sqlite-functions.txt.xz', 'typed-streams-function')
    for mode in ('noinline', 'inline'):
        w = records(base / f'function-work-{mode}.txt.xz', 'tier1-function-work')
        assert s.keys() == w.keys()
        assert all(w[name]['entries'] == s[name]['entries'] for name in s)
        print(f'\nSQLite {mode}, grouped by loops in input function')
        groups = {'all': list(s),
                  'no loops': [n for n in s if s[n]['loops'] == 0],
                  'loops': [n for n in s if s[n]['loops'] > 0],
                  'irregular': [n for n in s if s[n]['irregular'] > 0]}
        for label, names in groups.items():
            print(f'  {label} ({len(names)} functions)')
            for metric in ('entries', 'rows', 'records', 'front', 'back'):
                total = sum(r[metric] for r in w.values())
                n = sum(w[name][metric] for name in names)
                print(f'    {metric:8s} {n:12,d} / {total:12,d} = {100*n/total:.3f}%')
        a = sum(w[n]['rows'] for n in groups['no loops'])
        b = sum(w[n]['rows'] for n in groups['loops'])
        lo, hi = 18*a + 60*b, 35*a + 120*b
        print(f'  §4 rates × historical rows: {lo/1e6:.2f}–{hi/1e6:.2f} M cycles')
        print(f'  Same proportions at 450k rows: {lo*.45/(a+b):.2f}–{hi*.45/(a+b):.2f} M cycles')


def historical_kernels(root):
    with (root / TIMES).open() as f:
        rows = [r for r in csv.DictReader(f, delimiter='\t')
                if r['arch'] == 'znver5' and r['build'] == 'clang']
    print('\nArchived Clang 23.1.4 -O2 on the 9700X, medians across placements')
    for kernel in ('prefix_sum_i32', 'matmul_f32', 'find_u8', 'crc32_table'):
        samples = [r for r in rows if r['kernel'] == kernel]
        assert sorted(int(r['pad']) for r in samples) == [0, 16, 32, 48]
        cycles = statistics.median(float(r['cycles_per_element']) for r in samples)
        ns = statistics.median(float(r['ns_per_element']) for r in samples)
        print(f'  {kernel}: {cycles:.6f} cycles/element, {ns:.6f} ns/element')
        if kernel == 'prefix_sum_i32':
            print(f'    10x budget for 16 elements = {cycles*16/10:.4f} cycles')
        if kernel == 'matmul_f32':
            print(f'    At 2 FLOPs per element = {2/ns:.2f} GFLOP/s')
            print(f'    32 scalar FMAs/cycle × cycles per FMA = {32*cycles:.2f}x')


def crc_counterexample():
    def entry(c):
        for _ in range(8):
            c = (c >> 1) ^ (0xedb88320 if c & 1 else 0)
        return c
    t = [entry(i) for i in range(256)]
    u = [x ^ (i & 1) for i, x in enumerate(t)]
    assert all(u[i ^ j] == u[i] ^ u[j] for i in range(256) for j in range(256))
    assert t[128] == u[128] == 0xedb88320 and t[1] != u[1]
    print('CRC counterexample passes all 65,536 linearity tests')
    print(f'  t[128] = u[128] = {u[128]:#x}, t[1] = {t[1]:#x}, u[1] = {u[1]:#x}')


def inspect_compiler(args, temp, root):
    cc = args.clang
    print(subprocess.check_output([cc, '--version'], text=True).splitlines()[0])
    c = temp / 'probes.c'
    c.write_text(PROBES)
    rounding = temp / 'rounding.c'
    rounding.write_text(ROUNDING)
    exe = temp / 'rounding'
    subprocess.run([cc, '-O2', '-ffp-contract=off', rounding, '-lm', '-o', exe], check=True)
    print(subprocess.check_output([exe], text=True).strip())
    inputs = [(c, ['victim', 'compact', 'bitrev', 'bits'])]
    kernels = ['k_matmul_f32', 'k_prefix_sum_i32', 'k_find_u8', 'k_count_eq_u8', 'k_crc32_table']
    if root:
        src = root / SUITE / 'kernels.c'
        inputs.append((src, kernels))
    for extra in ([], ['-fno-strict-aliasing', '-fwrapv', '-ffp-contract=off']):
        flags = ['-O3', '-march=znver5', *extra]
        print('\n' + ' '.join(flags))
        for path, names in inputs:
            asm = subprocess.check_output([cc, *flags, '-S', '-masm=intel', '-o', '-', path], text=True)
            for name in names:
                body = re.search(rf'^{name}:.*?^\.Lfunc_end', asm, re.M | re.S).group(0)
                ops = re.findall(r'^\s*([a-z][a-z0-9]*)\s', body, re.M)
                vector_ops = sorted({op for op in ops if op.startswith('v') or op == 'popcnt'})
                print(f'  {name}:', ' '.join(ops if name == 'victim' else vector_ops)
                      or 'no vector mnemonic or popcnt')
                if name in ('bitrev', 'k_matmul_f32'):
                    print('   ', next((s.strip().split('#')[0] for s in body.splitlines()
                                       if re.search(r'v(gf2p8affineqb|fmadd\w*ps|mulps)\s+zmm', s)), ''))
    if root and args.objcopy:
        for opt in ['O2', 'O3']:
            obj = temp / (opt + '.o')
            subprocess.run([cc, '-' + opt, '-march=znver5', '-ffunction-sections',
                            '-c', src, '-o', obj], check=True)
            for name in kernels:
                dest = temp / (name + '.' + opt)
                subprocess.run([args.objcopy, '--dump-section', f'.text.{name}={dest}', obj],
                               check=True)
        for name in kernels:
            a, b = [(temp / (name + '.' + o)).read_bytes() for o in ('O2', 'O3')]
            print(f'  {name} -O2 / -O3 .text equal: {a == b}, {len(a)} / {len(b)} bytes')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--performance', type=Path, help='Path to buster-performance checkout')
    parser.add_argument('--clang', default='clang', help='Clang executable')
    parser.add_argument('--objcopy', help='Optional llvm-objcopy executable for section comparisons')
    args = parser.parse_args()
    root = args.performance / 'docs/measurements' if args.performance else None
    if root:
        verify_input(root)
        sqlite_counts(root)
        historical_kernels(root)
    crc_counterexample()
    with tempfile.TemporaryDirectory() as d:
        inspect_compiler(args, Path(d), root)


if __name__ == '__main__':
    main()
