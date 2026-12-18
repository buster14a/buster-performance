#!/usr/bin/env python3
"""Generate disposable #5243 A/B variants (v1_tzcnt and v2_vpmullq8) + #5237 pad helper."""
import os
import shutil
import sys

def replace_once(path, old, new):
    with open(path, "r", encoding="utf-8") as f:
        text = f.read()
    cnt = text.count(old)
    if cnt != 1:
        raise RuntimeError(f"{path}: expected 1 match, got {cnt}")
    text = text.replace(old, new, 1)
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)

STOCK_FN = """// 4-way SoA T1S batch interner for 1..8B identifiers.
BUSTER_WF_HOT_FE
static void wf_intern_batch_t1s_4w(WfEngine* restrict eng, uint32_t seg_base, const uint16_t* restrict idxs, uint32_t count)
{
    WfTile* const restrict tile = eng->tile;
    uint8_t* const restrict kinds = tile->kind + seg_base;
    const uint8_t* const restrict lens = tile->tok_len + seg_base;
    uint32_t* const restrict datas = tile->data + seg_base;
    const uint8_t* const restrict src = eng->src;

    WfT1sMissCtx ctx = { eng, seg_base, 0u, count };
    const WfT1Set8* t1s_sets = eng->t1s_sets;
    uint32_t rsh = 64u - eng->t1s_shift;
    const uint16_t* p = idxs;
    const uint16_t* const pe = idxs + count;
#pragma clang loop vectorize(disable) unroll(disable)
    for (; p < pe; p += 1u)
    {
        const uint32_t idx = *p;
        const uint32_t o = datas[idx];
        const uint64_t k = wf_load_key8_src(src + o, lens[idx]);
        const uint32_t sidx = (uint32_t)((k * UINT64_C(0x9e3779b97f4a7c15)) >> rsh);
        const WfT1Set8* const st = t1s_sets + sidx;
        const __mmask8 m = _mm256_cmpeq_epi64_mask(_mm256_load_si256((const __m256i*)st->k),
                                                   _mm256_set1_epi64x((long long)k));
        if (__builtin_expect(m != 0u, 1))
        {
            const __m256i vdk = _mm256_maskz_compress_epi64(m, _mm256_load_si256((const __m256i*)st->dk));
            const uint64_t dk = (uint64_t)_mm_cvtsi128_si64(_mm256_castsi256_si128(vdk));
            datas[idx] = (uint32_t)dk;
            kinds[idx] = (uint8_t)(dk >> 32);
        }
        else
        {
            wf_intern_t1s_miss_ctx(&ctx, idx, o, k, sidx);
            t1s_sets = ctx.eng->t1s_sets;
            rsh = 64u - ctx.eng->t1s_shift;
        }
    }
    ctx.eng->stats.l1_hits += (ctx.count - ctx.total_misses);
}"""

V1_TZCNT_FN = """// #5243 Variant 1: surgical TZCNT + scalar load replacing VPCOMPRESSQ + VMOVQ.
BUSTER_WF_HOT_FE
static void wf_intern_batch_t1s_4w(WfEngine* restrict eng, uint32_t seg_base, const uint16_t* restrict idxs, uint32_t count)
{
    WfTile* const restrict tile = eng->tile;
    uint8_t* const restrict kinds = tile->kind + seg_base;
    const uint8_t* const restrict lens = tile->tok_len + seg_base;
    uint32_t* const restrict datas = tile->data + seg_base;
    const uint8_t* const restrict src = eng->src;

    WfT1sMissCtx ctx = { eng, seg_base, 0u, count };
    const WfT1Set8* t1s_sets = eng->t1s_sets;
    uint32_t rsh = 64u - eng->t1s_shift;
    const uint16_t* p = idxs;
    const uint16_t* const pe = idxs + count;
#pragma clang loop vectorize(disable) unroll(disable)
    for (; p < pe; p += 1u)
    {
        const uint32_t idx = *p;
        const uint32_t o = datas[idx];
        const uint64_t k = wf_load_key8_src(src + o, lens[idx]);
        const uint32_t sidx = (uint32_t)((k * UINT64_C(0x9e3779b97f4a7c15)) >> rsh);
        const WfT1Set8* const st = t1s_sets + sidx;
        const __mmask8 m = _mm256_cmpeq_epi64_mask(_mm256_load_si256((const __m256i*)st->k),
                                                   _mm256_set1_epi64x((long long)k));
        if (__builtin_expect(m != 0u, 1))
        {
            const uint64_t dk = st->dk[_tzcnt_u32((uint32_t)m) & 3u];
            datas[idx] = (uint32_t)dk;
            kinds[idx] = (uint8_t)(dk >> 32);
        }
        else
        {
            wf_intern_t1s_miss_ctx(&ctx, idx, o, k, sidx);
            t1s_sets = ctx.eng->t1s_sets;
            rsh = 64u - ctx.eng->t1s_shift;
        }
    }
    ctx.eng->stats.l1_hits += (ctx.count - ctx.total_misses);
}"""

V2_VPMULLQ8_FN = """BUSTER_WF_PRESERVE_WARM_FE
static void wf_intern_t1s_miss8_cold(
    WfT1sMissCtx* restrict ctx, const uint16_t* restrict p,
    const uint32_t* restrict offs8, const uint64_t* restrict keys8,
    const uint32_t* restrict sidxs8, uint32_t miss_mask)
{
    const uint32_t start_shift = ctx->eng->t1s_shift;
    while (miss_mask != 0u)
    {
        const uint32_t j = (uint32_t)_tzcnt_u32(miss_mask);
        miss_mask &= miss_mask - 1u;
        const uint64_t k = keys8[j];
        const uint32_t sidx = (ctx->eng->t1s_shift == start_shift)
                                  ? sidxs8[j]
                                  : (uint32_t)((k * UINT64_C(0x9e3779b97f4a7c15)) >> (64u - ctx->eng->t1s_shift));
        ctx->total_misses += 1u;
        wf_intern_t1s_miss_body(ctx->eng, ctx->seg_base, p[j], offs8[j], k, sidx);
    }
}

// #5243 Variant 2: 8-wide VPMULLQ hash + branch-free miss-mask + TZCNT scalar load.
BUSTER_WF_HOT_FE
static void wf_intern_batch_t1s_4w(WfEngine* restrict eng, uint32_t seg_base, const uint16_t* restrict idxs, uint32_t count)
{
    WfTile* const restrict tile = eng->tile;
    uint8_t* const restrict kinds = tile->kind + seg_base;
    const uint8_t* const restrict lens = tile->tok_len + seg_base;
    uint32_t* const restrict datas = tile->data + seg_base;
    const uint8_t* const restrict src = eng->src;

    WfT1sMissCtx ctx = { eng, seg_base, 0u, count };
    const WfT1Set8* t1s_sets = eng->t1s_sets;
    uint32_t rsh = 64u - eng->t1s_shift;
    const __m512i vmul = _mm512_set1_epi64((long long)UINT64_C(0x9e3779b97f4a7c15));
    __m128i vrsh = _mm_cvtsi32_si128((int)rsh);
    const uint16_t* p = idxs;
    const uint16_t* const pe = idxs + count;

    uint32_t offs8[8] __attribute__((aligned(32)));
    uint64_t keys8[8] __attribute__((aligned(64)));
    uint32_t sidxs8[8] __attribute__((aligned(32)));

#pragma clang loop vectorize(disable) unroll(disable)
    for (; p + 8u <= pe; p += 8u)
    {
        const uint32_t i0 = p[0], i1 = p[1], i2 = p[2], i3 = p[3];
        const uint32_t i4 = p[4], i5 = p[5], i6 = p[6], i7 = p[7];
        const uint32_t o0 = datas[i0], o1 = datas[i1], o2 = datas[i2], o3 = datas[i3];
        const uint32_t o4 = datas[i4], o5 = datas[i5], o6 = datas[i6], o7 = datas[i7];
        offs8[0] = o0; offs8[1] = o1; offs8[2] = o2; offs8[3] = o3;
        offs8[4] = o4; offs8[5] = o5; offs8[6] = o6; offs8[7] = o7;
        const uint64_t k0 = wf_load_key8_src(src + o0, lens[i0]);
        const uint64_t k1 = wf_load_key8_src(src + o1, lens[i1]);
        const uint64_t k2 = wf_load_key8_src(src + o2, lens[i2]);
        const uint64_t k3 = wf_load_key8_src(src + o3, lens[i3]);
        const uint64_t k4 = wf_load_key8_src(src + o4, lens[i4]);
        const uint64_t k5 = wf_load_key8_src(src + o5, lens[i5]);
        const uint64_t k6 = wf_load_key8_src(src + o6, lens[i6]);
        const uint64_t k7 = wf_load_key8_src(src + o7, lens[i7]);
        const __m512i vk8 = _mm512_set_epi64(
            (long long)k7, (long long)k6, (long long)k5, (long long)k4,
            (long long)k3, (long long)k2, (long long)k1, (long long)k0);
        _mm512_store_si512((void*)keys8, vk8);
        const __m512i vs64 = _mm512_srl_epi64(_mm512_mullo_epi64(vk8, vmul), vrsh);
        _mm256_store_si256((__m256i*)sidxs8, _mm512_cvtepi64_epi32(vs64));

        uint32_t miss_mask = 0u;
#define WF_T1S_PROBE8(J, IDX, K) do { \\
            const WfT1Set8* const st_ = t1s_sets + sidxs8[(J)]; \\
            const uint32_t m_ = (uint32_t)_mm256_cmpeq_epi64_mask( \\
                _mm256_load_si256((const __m256i*)st_->k), \\
                _mm256_set1_epi64x((long long)(K))); \\
            const uint64_t dk_ = st_->dk[_tzcnt_u32(m_) & 3u]; \\
            datas[(IDX)] = (uint32_t)dk_; \\
            kinds[(IDX)] = (uint8_t)(dk_ >> 32); \\
            miss_mask |= (uint32_t)(m_ == 0u) << (J); \\
        } while (0)
        WF_T1S_PROBE8(0, i0, k0);
        WF_T1S_PROBE8(1, i1, k1);
        WF_T1S_PROBE8(2, i2, k2);
        WF_T1S_PROBE8(3, i3, k3);
        WF_T1S_PROBE8(4, i4, k4);
        WF_T1S_PROBE8(5, i5, k5);
        WF_T1S_PROBE8(6, i6, k6);
        WF_T1S_PROBE8(7, i7, k7);
#undef WF_T1S_PROBE8

        if (__builtin_expect(miss_mask != 0u, 0))
        {
            wf_intern_t1s_miss8_cold(&ctx, p, offs8, keys8, sidxs8, miss_mask);
            t1s_sets = ctx.eng->t1s_sets;
            rsh = 64u - ctx.eng->t1s_shift;
            vrsh = _mm_cvtsi32_si128((int)rsh);
        }
    }

#pragma clang loop vectorize(disable) unroll(disable)
    for (; p < pe; p += 1u)
    {
        const uint32_t idx = *p;
        const uint32_t o = datas[idx];
        const uint64_t k = wf_load_key8_src(src + o, lens[idx]);
        const uint32_t sidx = (uint32_t)((k * UINT64_C(0x9e3779b97f4a7c15)) >> rsh);
        const WfT1Set8* const st = t1s_sets + sidx;
        const __mmask8 m = _mm256_cmpeq_epi64_mask(_mm256_load_si256((const __m256i*)st->k),
                                                   _mm256_set1_epi64x((long long)k));
        if (__builtin_expect(m != 0u, 1))
        {
            const uint64_t dk = st->dk[_tzcnt_u32((uint32_t)m) & 3u];
            datas[idx] = (uint32_t)dk;
            kinds[idx] = (uint8_t)(dk >> 32);
        }
        else
        {
            wf_intern_t1s_miss_ctx(&ctx, idx, o, k, sidx);
            t1s_sets = ctx.eng->t1s_sets;
            rsh = 64u - ctx.eng->t1s_shift;
        }
    }
    ctx.eng->stats.l1_hits += (ctx.count - ctx.total_misses);
}"""

def main():
    if len(sys.argv) != 3:
        sys.exit("usage: gen_ab_5243.py <src_stock> <out_ab_root>")
    src_stock = sys.argv[1]
    out_root = sys.argv[2]

    for name, fn_code in [("v1_tzcnt", V1_TZCNT_FN), ("v2_vpmullq8", V2_VPMULLQ8_FN)]:
        dst = os.path.join(out_root, f"src-{name}")
        if os.path.exists(dst):
            shutil.rmtree(dst)
        shutil.copytree(src_stock, dst)
        intern_c = os.path.join(dst, "src/buster/compiler/c_wavefront_intern.c")
        replace_once(intern_c, STOCK_FN, fn_code)
        print(f"generated {dst}")

if __name__ == "__main__":
    main()
