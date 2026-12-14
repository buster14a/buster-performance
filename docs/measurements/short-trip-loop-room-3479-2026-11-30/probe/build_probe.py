# Builds the matched-entry short-call harness (#3479), adapted from the #3707 record's matched-entries/build.py:
# any number of variants, each kernel's function at the same entry address modulo 64 in every variant, one image
# per residue. Usage: python3 build.py TARGET VARIANT=OBJECT...  (run in this directory; writes TARGET/)
import re, sys, os, subprocess as sp
from pathlib import Path
def call(*args):
    sp.run(args, check=True)
def out(*args):
    return sp.check_output(args, text=True)
target = sys.argv[1]
variants = [a.split('=', 1) for a in sys.argv[2:]]
names = re.findall(r'\b(k_\w+)\(', Path('kernels.h').read_text())
assert len(names) == 25
work = Path(target)
work.mkdir(exist_ok=True)
s = Path('short.c').read_text()
s = s[:s.index('int main(')]
a = s.index('static uint64_t run_')
decl = ''.join(f'extern __typeof__({n}) {v}_{n};\n' for v, _ in variants for n in names)
decl += 'typedef struct {\n' + ''.join(f'    __typeof__(&{n}) {n};\n' for n in names) + '} Functions;\n'
decl += 'static const Functions variants[] = {\n' + ''.join('    {' + ', '.join(v + '_' + n for n in names) + '},\n' for v, _ in variants) + '};\nstatic const Functions *active;\n'
decl += 'static const char *const variant_names[] = {' + ', '.join(f'"{v}"' for v, _ in variants) + '};\n'
decl += ''.join(f'#define {n} active->{n}\n' for n in names)
s = s[:a] + decl + s[a:]
V = len(variants)
s += '''int main(int argc, char **argv)
{
    a8 = buffer(N_U8); b8 = buffer(N_U8); d8 = buffer(N_U8); f8 = buffer(N_U8);
    rgb8 = buffer(3 * N_RGB); g8 = buffer(N_RGB);
    a16 = buffer(BYTES); b16 = buffer(BYTES);
    a32 = buffer(BYTES); b32 = buffer(BYTES); d32 = buffer(BYTES); p32 = buffer(BYTES);
    a64 = buffer(BYTES); du32 = buffer(BYTES);
    af = buffer(BYTES); bf = buffer(BYTES); df = buffer(BYTES); yf = buffer(BYTES);
    ma = buffer(N_MAT * N_MAT * sizeof(float)); mb = buffer(N_MAT * N_MAT * sizeof(float)); mc = buffer(N_MAT * N_MAT * sizeof(float));
    aos = buffer(N_AOS * sizeof(Particle));
    if (argc == 6 && strcmp(argv[1], "probe") == 0) {
        /* probe KERNEL N REPS VARIANT: one variant's kernel called REPS times at N, for perf stat. */
        const Kernel *k = 0;
        for (unsigned index = 0; index < sizeof(kernels) / sizeof(*kernels); ++index) if (!strcmp(kernels[index].name, argv[2])) k = &kernels[index];
        if (!k) return 3;
        n = (size_t)atoi(argv[3]);
        long reps = atol(argv[4]);
        active = &variants[atoi(argv[5])];
        initialize();
        uint64_t total = 0;
        for (long r = 0; r < reps; ++r) total += k->run();
        printf("%llu\\n", (unsigned long long)total);
        return 0;
    }
    if (argc != 3) return 2;
    int verify = strcmp(argv[1], "verify") == 0;
    unsigned pad = verify ? 0 : (unsigned)atoi(argv[1]);
    unsigned rounds = verify ? 1u : (unsigned)atoi(argv[2]);
    const size_t small[] = {TRIPS};
    for (unsigned round = 0; round < rounds; ++round) {
        for (unsigned index = 0; index < sizeof(kernels) / sizeof(*kernels); ++index) {
            const Kernel *k = &kernels[index];
            for (unsigned t = 0; t < sizeof(small) / sizeof(*small); ++t) {
                n = small[t];
                int matmul = !strcmp(k->name, "matmul_f32");
                if (matmul && n > 17) continue;
                for (unsigned order = 0; order < VCOUNT; ++order) {
                    unsigned side = (round + t + index + pad / 16 + order) % VCOUNT;
                    active = &variants[side];
                    initialize();
                    uint64_t h = 0xcbf29ce484222325ull;
                    for (int r = 0; r < 3; ++r) {
                        uint64_t value = k->run();
                        h = digest_bytes(h, &value, sizeof(value));
                    }
                    h = digest_all(h);
                    initialize();
                    uint64_t reps = verify ? 1 : matmul ? (n > 8 ? 2048 : 16384) : n > 16 ? 65536 : 262144;
                    for (unsigned r = 0; r < 128; ++r) k->run();
                    double elapsed = time_reps(k, reps);
                    printf("%s %u %s %zu %llu %.9f %016llx\\n", variant_names[side], round, k->name, n, (unsigned long long)reps, elapsed, (unsigned long long)h);
                }
            }
        }
    }
    return 0;
}
'''.replace('VCOUNT', str(V)).replace('TRIPS', os.environ.get('TRIPS', '0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 31, 32, 33, 64, 65'))
(work / 'matched.c').write_text(s)
call('clang', '-O2', '-I.', '-c', str(work / 'matched.c'), '-o', str(work / 'matched.o'))
for v, obj in variants:
    for n in names:
        local = work / f'{v}-{n}.local.o'
        call('objcopy', '--keep-global-symbol=' + n, obj, str(local))
        call('objcopy', '--redefine-sym', n + '=' + v + '_' + n, str(local), str(work / f'{v}-{n}.o'))
        local.unlink()
for pad in [0, 16, 32, 48]:
    objs = []
    for n in names:
        for v, _ in variants:
            symbol = v + '_' + n
            o = work / f'{v}-{n}.o'
            offset = next(int(l.split()[0], 16) for l in out('nm', '-n', str(o)).splitlines() if l.split()[-1] == symbol)
            gap = (pad - offset) % 64
            p = work / f'pad-{gap}'
            if not Path(str(p) + '.o').exists():
                Path(str(p) + '.s').write_text(f'.text\n.p2align 6\n.fill {gap},1,0x90\n.section .note.GNU-stack,"",@progbits\n')
                call('clang', '-c', str(p) + '.s', '-o', str(p) + '.o')
            objs.extend([str(p) + '.o', str(o)])
    exe = work / f'bench-{pad}'
    call('clang', '-no-pie', str(work / 'matched.o'), *objs, '-lm', '-o', str(exe))
    symbols = [l for l in out('nm', '-n', str(exe)).splitlines() if re.search(r'\b(?:' + '|'.join(v for v, _ in variants) + r')_k_\w+$', l)]
    assert len(symbols) == 25 * V and all(int(l.split()[0], 16) % 64 == pad for l in symbols), symbols[:4]
    (work / f'address-{pad}.txt').write_text('\n'.join(symbols) + '\n')
