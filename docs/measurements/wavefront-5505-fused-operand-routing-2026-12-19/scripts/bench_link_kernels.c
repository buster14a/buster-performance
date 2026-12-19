#define _GNU_SOURCE
#include <x86intrin.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const uint8_t w_lut[64] __attribute__((aligned(64))) = {
    [1]=32,[2]=32,[3]=32,[4]=32,[5]=32,[6]=32,
    [26]=30,[27]=30,[28]=29,[32]=5,[45]=12,[46]=14,[47]=16,
    [48]=18,[49]=18,[50]=20,[51]=20,[52]=20,[53]=20,[54]=22,[55]=22,
    [56]=24,[57]=24,[58]=26,[59]=26,[60]=26,[61]=29,
};
static const uint8_t lg_lut[64] __attribute__((aligned(64))) = {
    [0]=31,[7]=31,[8]=31,[9]=31,[10]=31,[11]=31,[12]=31,[13]=31,[14]=31,[15]=31,
    [16]=0,[17]=31,[18]=0,[19]=31,[20]=0,[21]=31,[22]=0,[23]=0,[24]=6,[25]=6,
    [29]=31,[30]=31,[31]=31,[33]=31,[34]=31,[35]=31,[36]=31,[37]=31,[38]=31,[39]=31,[40]=31,[41]=31,[42]=31,
    [43]=8,[44]=10,[62]=31,[63]=31,
};
static const uint8_t rg_lut[64] __attribute__((aligned(64))) = {
    [0]=31,[7]=31,[8]=31,[9]=31,[10]=31,[11]=31,[12]=31,[13]=31,[14]=31,[15]=31,
    [16]=31,[17]=0,[18]=31,[19]=0,[20]=31,[21]=0,[22]=0,[23]=0,[24]=6,[25]=6,
    [29]=31,[30]=31,[31]=31,[33]=31,[34]=31,[35]=31,[36]=31,[37]=31,[38]=31,[39]=31,[40]=31,[41]=31,[42]=31,
    [43]=8,[44]=10,[62]=31,[63]=31,
};

static inline uint64_t rdtscp_now(void)
{
    unsigned aux;
    return __rdtscp(&aux);
}

__attribute__((noinline))
static uint64_t run_link64(const uint8_t* buf, size_t n, int do_rev, int reps)
{
    const __m512i lut_w  = _mm512_load_si512((const void*)w_lut);
    const __m512i lut_lg = _mm512_load_si512((const void*)lg_lut);
    const __m512i lut_rg = _mm512_load_si512((const void*)rg_lut);
    const __m512i v1 = _mm512_set1_epi8(1);
    const __m512i vc0 = _mm512_set1_epi8((char)0xc0);
    const __m512i v0 = _mm512_setzero_si512();
    const __m512i v6 = _mm512_set1_epi8(6);
    const __m512i v17 = _mm512_set1_epi8(17);
    const __m512i v21 = _mm512_set1_epi8(21);
    const __m512i v29 = _mm512_set1_epi8(29);
    const __m512i v31 = _mm512_set1_epi8(31);
    const __m512i v32 = _mm512_set1_epi8(32);
    const __m512i v47 = _mm512_set1_epi8(47);
    const __m512i v56 = _mm512_set1_epi8(56);
    const __m512i v57 = _mm512_set1_epi8(57);
    const __m512i v58 = _mm512_set1_epi8(58);
    const __m512i v62 = _mm512_set1_epi8(62);
    const __m512i vff = _mm512_set1_epi8((char)0xff);
    const __m512i idx_m1 = _mm512_set_epi8(
        62,61,60,59,58,57,56,55,54,53,52,51,50,49,48,47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,31,
        30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0,0);
    const __m512i idx_p1 = _mm512_set_epi8(
        63,63,62,61,60,59,58,57,56,55,54,53,52,51,50,49,48,47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,
        32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1);
    const __m512i v_id = _mm512_set_epi8(
        63,62,61,60,59,58,57,56,55,54,53,52,51,50,49,48,47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,
        31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0);

    __m512i acc = v0;
    for (int r = 0; r < reps; r += 1)
    {
        for (size_t i = 0; i + 64 <= n; i += 64)
        {
            const __m512i vk = _mm512_loadu_si512((const void*)(buf + i));
            const __mmask64 m_lt64 = _mm512_testn_epi8_mask(vk, vc0);
            __m512i w = _mm512_maskz_permutexvar_epi8(m_lt64, vk, lut_w);
            const __m512i vk_prev = _mm512_maskz_permutexvar_epi8(UINT64_C(0xfffffffffffffffe), idx_m1, vk);
            const __mmask64 prev_val = (_mm512_cmple_epu8_mask(vk_prev, v6) & _mm512_cmpneq_epu8_mask(vk_prev, v0)) |
                                       _mm512_cmpeq_epu8_mask(vk_prev, v17) | _mm512_cmpeq_epu8_mask(vk_prev, v21) |
                                       _mm512_cmpge_epu8_mask(vk_prev, v62);
            const __mmask64 is_u = _mm512_cmpeq_epu8_mask(vk, v47) | _mm512_cmpeq_epu8_mask(vk, v56) |
                                   _mm512_cmpeq_epu8_mask(vk, v57) | _mm512_cmpeq_epu8_mask(vk, v58);
            w = _mm512_mask_mov_epi8(w, is_u & ~prev_val, v29);
            const __m512i w_odd = _mm512_and_si512(w, v1);
            const __m512i w_lthr = _mm512_add_epi8(w, w_odd);
            const __m512i w_rthr = _mm512_add_epi8(w, _mm512_xor_si512(w_odd, v1));
            __m512i L = idx_m1, R = idx_p1;
            for (int k = 0; k < 4; k += 1)
            {
                const __mmask64 sL = _mm512_cmplt_epu8_mask(_mm512_permutexvar_epi8(L, w), w_lthr);
                const __mmask64 sR = _mm512_cmplt_epu8_mask(_mm512_permutexvar_epi8(R, w), w_rthr);
                L = _mm512_mask_permutexvar_epi8(L, ~sL, L, L);
                R = _mm512_mask_permutexvar_epi8(R, ~sR, R, R);
            }
            const __m512i wL = _mm512_permutexvar_epi8(L, w);
            const __m512i wR = _mm512_permutexvar_epi8(R, w);
            const __mmask64 res = _mm512_cmplt_epu8_mask(wL, w_lthr) & _mm512_cmplt_epu8_mask(wR, w_rthr);
            const __m512i lgL = _mm512_permutexvar_epi8(L, _mm512_mask_permutexvar_epi8(v31, m_lt64, vk, lut_lg));
            const __m512i rgR = _mm512_permutexvar_epi8(R, _mm512_mask_permutexvar_epi8(v31, m_lt64, vk, lut_rg));
            const __m512i str = _mm512_max_epu8(wL, wR);
            const __mmask64 take = _mm512_cmpneq_epu8_mask(w, v0) & UINT64_C(0x7ffffffffffffffe) & res &
                                   _mm512_cmplt_epu8_mask(str, v32) & _mm512_cmpgt_epu8_mask(str, _mm512_max_epu8(lgL, rgR));
            const __mmask64 prefL = _mm512_cmpgt_epu8_mask(wL, wR) | (_mm512_cmpeq_epu8_mask(wL, wR) & _mm512_testn_epi8_mask(wL, v1));
            const __m512i owner = _mm512_mask_mov_epi8(vff, take, _mm512_mask_mov_epi8(R, prefL, L));
            acc = _mm512_xor_si512(acc, owner);
            if (do_rev)
            {
                const __m512i L2 = _mm512_permutexvar_epi8(L, L), L4 = _mm512_permutexvar_epi8(L2, L2);
                __m512i cL = idx_m1, t = _mm512_permutexvar_epi8(cL, L4);
                cL = _mm512_mask_mov_epi8(cL, _mm512_cmpgt_epu8_mask(t, L), t);
                t = _mm512_permutexvar_epi8(cL, L2);
                cL = _mm512_mask_mov_epi8(cL, _mm512_cmpgt_epu8_mask(t, L), t);
                t = _mm512_permutexvar_epi8(cL, L);
                cL = _mm512_mask_mov_epi8(cL, _mm512_cmpgt_epu8_mask(t, L), t);
                const __m512i lc = _mm512_mask_mov_epi8(vff, _mm512_cmpeq_epu8_mask(_mm512_permutexvar_epi8(cL, owner), v_id), cL);

                const __m512i R2 = _mm512_permutexvar_epi8(R, R), R4 = _mm512_permutexvar_epi8(R2, R2);
                __m512i cR = idx_p1; t = _mm512_permutexvar_epi8(cR, R4);
                cR = _mm512_mask_mov_epi8(cR, _mm512_cmplt_epu8_mask(t, R), t);
                t = _mm512_permutexvar_epi8(cR, R2);
                cR = _mm512_mask_mov_epi8(cR, _mm512_cmplt_epu8_mask(t, R), t);
                t = _mm512_permutexvar_epi8(cR, R);
                cR = _mm512_mask_mov_epi8(cR, _mm512_cmplt_epu8_mask(t, R), t);
                const __m512i rc = _mm512_mask_mov_epi8(vff, _mm512_cmpeq_epu8_mask(_mm512_permutexvar_epi8(cR, owner), v_id), cR);
                acc = _mm512_xor_si512(acc, _mm512_xor_si512(lc, rc));
            }
        }
    }
    return (uint64_t)_mm_cvtsi128_si64(_mm512_castsi512_si128(acc));
}

// 16-token XMM VPSHUFB (1-cycle latency on Zen 5!) pointer jumping (3 rounds -> jumps 1, 2, 4, 8)
__attribute__((noinline))
static uint64_t run_link16_xmm(const uint8_t* buf, size_t n, int do_rev, int reps)
{
    const __m512i lut_w  = _mm512_load_si512((const void*)w_lut);
    const __m512i lut_lg = _mm512_load_si512((const void*)lg_lut);
    const __m512i lut_rg = _mm512_load_si512((const void*)rg_lut);
    const __m128i v1 = _mm_set1_epi8(1);
    const __m128i vc0 = _mm_set1_epi8((char)0xc0);
    const __m128i v0 = _mm_setzero_si128();
    const __m128i v6 = _mm_set1_epi8(6);
    const __m128i v17 = _mm_set1_epi8(17);
    const __m128i v21 = _mm_set1_epi8(21);
    const __m128i v29 = _mm_set1_epi8(29);
    const __m128i v31 = _mm_set1_epi8(31);
    const __m128i v32 = _mm_set1_epi8(32);
    const __m128i v47 = _mm_set1_epi8(47);
    const __m128i v56 = _mm_set1_epi8(56);
    const __m128i v57 = _mm_set1_epi8(57);
    const __m128i v58 = _mm_set1_epi8(58);
    const __m128i v62 = _mm_set1_epi8(62);
    const __m128i vff = _mm_set1_epi8((char)0xff);
    const __m128i idx_m1 = _mm_set_epi8(14,13,12,11,10,9,8,7,6,5,4,3,2,1,0,0);
    const __m128i idx_p1 = _mm_set_epi8(15,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1);
    const __m128i v_id   = _mm_set_epi8(15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0);

    __m128i acc = v0;
    for (int r = 0; r < reps; r += 1)
    {
        for (size_t i = 0; i + 16 <= n; i += 16)
        {
            const __m128i vk = _mm_loadu_si128((const void*)(buf + i));
            const __mmask16 m_lt64 = _mm_testn_epi8_mask(vk, vc0);
            const __m512i vk512 = _mm512_zextsi128_si512(vk);
            __m128i w = _mm_maskz_mov_epi8(m_lt64, _mm512_castsi512_si128(_mm512_permutexvar_epi8(vk512, lut_w)));
            const __m128i vk_prev = _mm_bslli_si128(vk, 1);
            const __mmask16 prev_val = (_mm_cmple_epu8_mask(vk_prev, v6) & _mm_cmpneq_epu8_mask(vk_prev, v0)) |
                                       _mm_cmpeq_epu8_mask(vk_prev, v17) | _mm_cmpeq_epu8_mask(vk_prev, v21) |
                                       _mm_cmpge_epu8_mask(vk_prev, v62);
            const __mmask16 is_u = _mm_cmpeq_epu8_mask(vk, v47) | _mm_cmpeq_epu8_mask(vk, v56) |
                                   _mm_cmpeq_epu8_mask(vk, v57) | _mm_cmpeq_epu8_mask(vk, v58);
            w = _mm_mask_mov_epi8(w, is_u & ~prev_val, v29);
            const __m128i w_odd = _mm_and_si128(w, v1);
            const __m128i w_lthr = _mm_add_epi8(w, w_odd);
            const __m128i w_rthr = _mm_add_epi8(w, _mm_xor_si128(w_odd, v1));
            __m128i L = idx_m1, R = idx_p1;
            for (int k = 0; k < 3; k += 1)
            {
                const __mmask16 sL = _mm_cmplt_epu8_mask(_mm_shuffle_epi8(w, L), w_lthr);
                const __mmask16 sR = _mm_cmplt_epu8_mask(_mm_shuffle_epi8(w, R), w_rthr);
                L = _mm_mask_shuffle_epi8(L, ~sL, L, L);
                R = _mm_mask_shuffle_epi8(R, ~sR, R, R);
            }
            const __m128i wL = _mm_shuffle_epi8(w, L);
            const __m128i wR = _mm_shuffle_epi8(w, R);
            const __mmask16 res = _mm_cmplt_epu8_mask(wL, w_lthr) & _mm_cmplt_epu8_mask(wR, w_rthr);
            const __m128i lg_all = _mm_mask_mov_epi8(v31, m_lt64, _mm512_castsi512_si128(_mm512_permutexvar_epi8(vk512, lut_lg)));
            const __m128i rg_all = _mm_mask_mov_epi8(v31, m_lt64, _mm512_castsi512_si128(_mm512_permutexvar_epi8(vk512, lut_rg)));
            const __m128i lgL = _mm_shuffle_epi8(lg_all, L);
            const __m128i rgR = _mm_shuffle_epi8(rg_all, R);
            const __m128i str = _mm_max_epu8(wL, wR);
            const __mmask16 take = _mm_cmpneq_epu8_mask(w, v0) & 0x7ffeu & res &
                                   _mm_cmplt_epu8_mask(str, v32) & _mm_cmpgt_epu8_mask(str, _mm_max_epu8(lgL, rgR));
            const __mmask16 prefL = _mm_cmpgt_epu8_mask(wL, wR) | (_mm_cmpeq_epu8_mask(wL, wR) & _mm_testn_epi8_mask(wL, v1));
            const __m128i owner = _mm_mask_mov_epi8(vff, take, _mm_mask_mov_epi8(R, prefL, L));
            acc = _mm_xor_si128(acc, owner);
            if (do_rev)
            {
                const __m128i L2 = _mm_shuffle_epi8(L, L);
                __m128i cL = idx_m1, t = _mm_shuffle_epi8(L2, cL);
                cL = _mm_mask_mov_epi8(cL, _mm_cmpgt_epu8_mask(t, L), t);
                t = _mm_shuffle_epi8(L, cL);
                cL = _mm_mask_mov_epi8(cL, _mm_cmpgt_epu8_mask(t, L), t);
                const __m128i lc = _mm_mask_mov_epi8(vff, _mm_cmpeq_epu8_mask(_mm_shuffle_epi8(owner, cL), v_id), cL);

                const __m128i R2 = _mm_shuffle_epi8(R, R);
                __m128i cR = idx_p1; t = _mm_shuffle_epi8(R2, cR);
                cR = _mm_mask_mov_epi8(cR, _mm_cmplt_epu8_mask(t, R), t);
                t = _mm_shuffle_epi8(R, cR);
                cR = _mm_mask_mov_epi8(cR, _mm_cmplt_epu8_mask(t, R), t);
                const __m128i rc = _mm_mask_mov_epi8(vff, _mm_cmpeq_epu8_mask(_mm_shuffle_epi8(owner, cR), v_id), cR);
                acc = _mm_xor_si128(acc, _mm_xor_si128(lc, rc));
            }
        }
    }
    return (uint64_t)_mm_cvtsi128_si64(acc);
}

int main(int argc, char** argv)
{
    if (argc < 3) { fprintf(stderr, "usage: %s <tokfile> <mode: 64f|64b|16f|16b> [reps]\n", argv[0]); return 1; }
    FILE* f = fopen(argv[1], "rb");
    if (!f) { perror("fopen"); return 1; }
    fseek(f, 0, SEEK_END);
    size_t n = (size_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t* buf = aligned_alloc(64, (n + 128) & ~(size_t)63);
    memset(buf, 0, (n + 128) & ~(size_t)63);
    if (fread(buf, 1, n, f) != n) { perror("fread"); return 1; }
    fclose(f);
    int reps = argc >= 4 ? atoi(argv[3]) : 200;
    const char* m = argv[2];
    uint64_t sink = 0;
    // warm 10
    if (strcmp(m, "64f") == 0) sink ^= run_link64(buf, n, 0, 10);
    else if (strcmp(m, "64b") == 0) sink ^= run_link64(buf, n, 1, 10);
    else if (strcmp(m, "16f") == 0) sink ^= run_link16_xmm(buf, n, 0, 10);
    else if (strcmp(m, "16b") == 0) sink ^= run_link16_xmm(buf, n, 1, 10);
    else { fprintf(stderr, "bad mode\n"); return 1; }

    uint64_t t0 = rdtscp_now();
    if (strcmp(m, "64f") == 0) sink ^= run_link64(buf, n, 0, reps);
    else if (strcmp(m, "64b") == 0) sink ^= run_link64(buf, n, 1, reps);
    else if (strcmp(m, "16f") == 0) sink ^= run_link16_xmm(buf, n, 0, reps);
    else if (strcmp(m, "16b") == 0) sink ^= run_link16_xmm(buf, n, 1, reps);
    uint64_t t1 = rdtscp_now();
    double cyc_pass = (double)(t1 - t0) / (double)reps;
    size_t wins = (m[0] == '6') ? (n / 64) : (n / 16);
    printf("mode=%s n_toks=%zu wins=%zu reps=%d cyc_per_pass_M=%.4f cyc_per_tok=%.4f cyc_per_win=%.2f sink=%llx\n",
           m, n, wins, reps, cyc_pass / 1e6, cyc_pass / (double)n, cyc_pass / (double)wins, (unsigned long long)sink);
    free(buf);
    return 0;
}
