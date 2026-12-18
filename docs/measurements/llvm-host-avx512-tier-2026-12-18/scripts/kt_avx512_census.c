/* objdump -d --no-show-raw-insn BIN | kt_avx512_census > addresses.txt
   Prints "symbol+0xOFFSET" for each instruction that needs AVX-512 (ZMM, mask registers,
   xmm16-31/ymm16-31, or an EVEX-only mnemonic); per-function counts go to stderr. */
#include <regex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const pattern =
    "%zmm|%k[0-7]|%[xy]mm(1[6-9]|2[0-9]|3[01])\\b"
    "|[[:space:]](vpternlog|vpermt2|vpermi2|vp?compress|vp?expand|vpmovm2|vpmov[bwdq]2m"
    "|vpmovu?s?(qd|qw|qb|dw|db|wb)[[:space:]]|vpro[lr]|vpsravw|vpsravq|vpsllvw|vpsrlvw"
    "|vpbroadcastm|vpconflict|vplzcnt|valign|vrndscale|vgetexp|vgetmant|vscalef|vrcp14|vrsqrt14"
    "|vfixupimm|vrange|vreduce|vdbpsadbw|vpmultishiftqb|vpermb|vpermw|vpopcnt|vpshl?d|vpshrd"
    "|vcvtt?p[sd]2u|vcvtu|vcvtt?p[sd]2qq|vcvtqq2|vpabsq|vpm(ax|in)[su]q|vpmullq"
    "|v(extract|insert)[if](32x4|32x8|64x2|64x4)|vbroadcast[if](32x|64x)|vshuf[if](32x4|64x2)"
    "|vp?blendm|vmovdqu(8|16|32|64)|vmovdqa(32|64)|kmov|kand|kor|kxor|knot|kshift|kunpck|ktest|kortest|kadd)";

int main(void)
{
    regex_t re;
    int result = 1;
    if (regcomp(&re, pattern, REG_EXTENDED | REG_NOSUB) == 0)
    {
        char line[4096];
        char sym[2048] = "";
        unsigned long base = 0;
        unsigned long fn_hits = 0;
        unsigned long total = 0;
        unsigned long functions = 0;
        while (fgets(line, sizeof(line), stdin) != NULL)
        {
            unsigned long addr = 0;
            char name[2048];
            if (sscanf(line, "%lx <%2047[^>]>:", &addr, name) == 2 && strchr(line, '\t') == NULL)
            {
                if (fn_hits != 0)
                {
                    fprintf(stderr, "%lu %s\n", fn_hits, sym);
                    functions += 1;
                }
                strcpy(sym, name);
                base = addr;
                fn_hits = 0;
            }
            else if (sscanf(line, " %lx:", &addr) == 1 && strchr(line, '\t') != NULL)
            {
                if (regexec(&re, line, 0, NULL, 0) == 0)
                {
                    printf("%s+0x%lx\n", sym, addr - base);
                    fn_hits += 1;
                    total += 1;
                }
            }
        }
        if (fn_hits != 0)
        {
            fprintf(stderr, "%lu %s\n", fn_hits, sym);
            functions += 1;
        }
        fprintf(stderr, "total %lu instructions in %lu functions\n", total, functions);
        regfree(&re);
        result = 0;
    }
    return result;
}
