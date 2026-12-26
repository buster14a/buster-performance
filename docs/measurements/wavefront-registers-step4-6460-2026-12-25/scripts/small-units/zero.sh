#!/bin/bash
# zero.sh TREE OUT: a driver that counts the bytes of each memset and zalloc by the place that asks, and prints them when it ends
S=/tmp/claude-0/s/038137940478/scratchpad/step4; O=/dev/shm/zero-$(basename $1); rm -rf $O; mkdir -p $O/build; (cd $1; git ls-files -z build.sh src tools cmake | xargs -0 cp --parents -t $O 2>/dev/null); python3 - $O <<'P'
import sys,re
O=sys.argv[1]; p=O+'/src/buster/compiler/c_wavefront_sys.h'; s=open(p).read()
def rep(a,b,k=1):
    global s
    assert s.count(a)==k,(s.count(a),a[:90]); s=s.replace(a,b)
rep('''__attribute__((noreturn)) static inline void wf_sys_exit(int code)
{
''','''typedef struct ZcRow ZcRow; struct ZcRow { const char* at; int line; int kind; uint64_t calls, bytes; };
extern ZcRow zc_rows[4096]; extern int zc_on; void zc_print(void);
static inline __attribute__((always_inline)) void zc_note(const char* at, int line, int kind, uint64_t n) { if (zc_on) { uint32_t h = ((uint32_t)line * 2654435761u + (uint32_t)kind) >> 20; while (zc_rows[h].at != 0 && (zc_rows[h].line != line || zc_rows[h].at != at || zc_rows[h].kind != kind)) h = (h + 1u) & 4095u; zc_rows[h].at = at; zc_rows[h].line = line; zc_rows[h].kind = kind; zc_rows[h].calls += 1u; zc_rows[h].bytes += n; } }
#define ZC_MEMSET(d, c, n) ({ const uint64_t zc_n = (uint64_t)(n); zc_note(__func__, __LINE__, 0, zc_n); memset((d), (c), zc_n); })
#define ZC_ZALLOC(a, b, c) ({ const uint64_t zc_n = (uint64_t)(b); zc_note(__func__, __LINE__, 1, zc_n); wf_opt_ir_arena_zalloc((a), zc_n, (c)); })
#define ZC_B2ZALLOC(a, b) ({ const uint64_t zc_n = (uint64_t)(b); zc_note(__func__, __LINE__, 2, zc_n); wf_b2_soa_zalloc((a), zc_n); })
__attribute__((noreturn)) static inline void wf_sys_exit(int code)
{
    zc_print();
''')
open(p,'w').write(s)
p=O+'/tools/wavefront/wf_cc_start.c'; s=open(p).read()
rep('static int wf_cc_main(int argc, char** argv);\n','''static int wf_cc_main(int argc, char** argv);
ZcRow zc_rows[4096]; int zc_on = 1;
void zc_print(void) { zc_on = 0; for (int k = 0; k < 4096; k += 1) if (zc_rows[k].at != 0) { char b[256]; int n = 0; const char* a = zc_rows[k].at; while (*a && n < 100) b[n++] = *a++; b[n++] = ' '; uint64_t v[4] = { (uint64_t)zc_rows[k].line, (uint64_t)zc_rows[k].kind, zc_rows[k].calls, zc_rows[k].bytes }; for (int j = 0; j < 4; j += 1) { char t[24]; int m = 0; do { t[m++] = (char)('0' + v[j] % 10u); v[j] /= 10u; } while (v[j] != 0); while (m > 0) b[n++] = t[--m]; b[n++] = j == 3 ? '\\n' : ' '; } (void)wf_sys_call3(SYS_write, 2, (long)b, n); } }
''')
open(p,'w').write(s)
import glob
for p in glob.glob(O+'/src/buster/compiler/c_wavefront*.c')+glob.glob(O+'/src/buster/compiler/c_wavefront_base.h'):
    s=open(p).read(); t=re.sub(r'(?<![\w>.])memset\(',"ZC_MEMSET(",s)
    t=re.sub(r'(?<![\w>.*])(?<!static void\* )(?<!void\* )wf_opt_ir_arena_zalloc\(','ZC_ZALLOC(',t); t=re.sub(r'(?<!static )(?<!\w)wf_b2_soa_zalloc\((?!WfOpt)','ZC_B2ZALLOC(',t)
    if t!=s: open(p,'w').write(t)
P
sed 's/-Werror//g; s/ -c / -w -c /' $S/../step1/build-opt.sh > $S/rt/bz.sh; bash $S/rt/bz.sh $O $2 2>&1 | grep -E "error" -A6 | head -40; ls -la $2 | cut -c20-
