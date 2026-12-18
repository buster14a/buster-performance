import pathlib, shutil, sys

root = pathlib.Path(sys.argv[1])
src_base = root / "src"

def patch_file(tree, rel, reps):
    p = tree / rel
    txt = p.read_text()
    for name, old, new in reps:
        c = txt.count(old)
        if c != 1:
            raise RuntimeError(f"{tree.name}/{rel}: '{name}' matched {c} times")
        txt = txt.replace(old, new, 1)
    p.write_text(txt)

P1_WAVEFRONT = (
    "disable_use_raw_full_tile",
    """            const bool use_raw = (BUSTER_WF_PP_SUBTILE_CAP != 0u && eng->has_macros && !eng->pp_deferred_macro && !eng->hdr_rec_active &&
                                  ((uint64_t)eng->cur_src_end - eng->lex_pos >= 4096u || eng->inc_depth != 0u));""",
    """            const bool use_raw = false; // V3.5-B P1: full-tile 49,152 direct-to-tile zero-copy macro-free + Tag-2/3 bypass"""
)

P1_EXPAND_TILE = (
    "smart_swap_or_detach",
    """        if (detach_pos != UINT32_MAX)
        {
            const uint32_t rem = wf_pp_detach_tail_cold(tile, detach_pos, count);
            res = wf_pp_expand_raw_to_tile(eng, tile->alt_kind, tile->alt_data, rem, detach_pos, start_count, detach_pos, is_eof);
        }""",
    """        if (detach_pos != UINT32_MAX)
        {
            if (detach_pos * 2u < count)
            {
                if (detach_pos > 0u)
                {
                    wf_soa_copy_warm(tile->alt_kind, tile->alt_data, tile->kind, tile->data, detach_pos);
                }
                uint8_t* const old_k = tile->kind;
                uint32_t* const old_d = tile->data;
                tile->kind = tile->alt_kind;
                tile->data = tile->alt_data;
                tile->alt_kind = old_k;
                tile->alt_data = old_d;
                res = wf_pp_expand_raw_to_tile(eng, old_k + detach_pos, old_d + detach_pos, count - detach_pos, detach_pos, start_count, detach_pos, is_eof);
            }
            else
            {
                const uint32_t rem = wf_pp_detach_tail_cold(tile, detach_pos, count);
                res = wf_pp_expand_raw_to_tile(eng, tile->alt_kind, tile->alt_data, rem, detach_pos, start_count, detach_pos, is_eof);
            }
        }"""
)

P2_OLD = """            while (in_i < src_end)
            {
                const uint32_t win_base = in_i;
                const uint32_t rem = src_end - win_base;
                const uint32_t win_len = rem < 64u ? rem : 64u;
                const uint32_t win_end = win_base + win_len;
                const __m512i vk = _mm512_loadu_si512((const void*)(src_k + win_base));
                uint64_t m_left = (uint64_t)_mm512_cmpeq_epi8_mask(vk, vmac);
                uint32_t target = 0u;
                uint32_t mac_id = 0u;
                uint64_t mf64 = 0u;
                if (BUSTER_LIKELY(out_n + win_len <= out_cap_eff))
                {
                    _mm512_storeu_si512((void*)(out_k + out_n), vk);
                    _mm512_storeu_si512((void*)(out_d + out_n), _mm512_loadu_si512((const void*)(src_d + win_base)));
                    _mm512_storeu_si512((void*)(out_d + out_n + 16u), _mm512_loadu_si512((const void*)(src_d + win_base + 16u)));
                    _mm512_storeu_si512((void*)(out_d + out_n + 32u), _mm512_loadu_si512((const void*)(src_d + win_base + 32u)));
                    _mm512_storeu_si512((void*)(out_d + out_n + 48u), _mm512_loadu_si512((const void*)(src_d + win_base + 48u)));

                    while (m_left != 0u)
                    {
                        const uint32_t b = (uint32_t)_tzcnt_u64(m_left);
                        target = win_base + b;
                        mac_id = src_d[target];
                        memcpy(&mf64, &mac_fast_id[mac_id], sizeof(mf64));
                        const uint32_t tag = (uint32_t)(uint8_t)mf64;
                        if (BUSTER_LIKELY((tag - 2u) <= 1u))
                        {
                            const uint32_t td = (uint32_t)(mf64 >> 32);
                            const uint32_t check_id = (tag == 3u) ? td : 0u;
                            if (BUSTER_LIKELY(!wf_pp_id_is_macro_bit(eng, check_id)))
                            {
                                const uint8_t tk = (uint8_t)(mf64 >> 8);
                                out_k[out_n + b] = tk;
                                out_d[out_n + b] = td;
                                if (BUSTER_UNLIKELY(tk == WF_TOK_FLOAT))
                                {
                                    tile->saw_float = true;
                                }
                                wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);
                                m_left &= m_left - 1u;
                                continue;
                            }
                        }
                        out_n += b;
                        in_i = target;
                        goto dispatch_macro;
                    }
                    out_n += win_len;
                    in_i = win_end;
                    continue;
                }
                else
                {
                    if (m_left == 0u)
                    {
                        out_n = wf_pp_spill_run_cold(eng, win_base, win_len, out_n);
                        if (eng->pp_p2_state.spilled)
                        {
                            out_cap_eff = 0u;
                        }
                        in_i = win_end;
                        continue;
                    }
                    const uint32_t b = (uint32_t)_tzcnt_u64(m_left);
                    target = win_base + b;
                    mac_id = src_d[target];
                    memcpy(&mf64, &mac_fast_id[mac_id], sizeof(mf64));
                    if (b != 0u)
                    {
                        out_n = wf_pp_spill_run_cold(eng, win_base, b, out_n);
                        if (eng->pp_p2_state.spilled)
                        {
                            out_cap_eff = 0u;
                        }
                    }
                    in_i = target;
                }

dispatch_macro:
                {"""

P2_NEW = """            while (in_i < src_end && !finished)
            {
                const uint32_t win_base = in_i;
                const uint32_t rem = src_end - win_base;
                const uint32_t win_len = rem < 64u ? rem : 64u;
                const uint32_t win_end = win_base + win_len;
                const __m512i vk = _mm512_loadu_si512((const void*)(src_k + win_base));
                uint64_t m_left = (uint64_t)_mm512_cmpeq_epi8_mask(vk, vmac);
                if (m_left == 0u)
                {
                    if (BUSTER_LIKELY(out_n + win_len <= out_cap_eff))
                    {
                        _mm512_storeu_si512((void*)(out_k + out_n), vk);
                        _mm512_storeu_si512((void*)(out_d + out_n), _mm512_loadu_si512((const void*)(src_d + win_base)));
                        _mm512_storeu_si512((void*)(out_d + out_n + 16u), _mm512_loadu_si512((const void*)(src_d + win_base + 16u)));
                        _mm512_storeu_si512((void*)(out_d + out_n + 32u), _mm512_loadu_si512((const void*)(src_d + win_base + 32u)));
                        _mm512_storeu_si512((void*)(out_d + out_n + 48u), _mm512_loadu_si512((const void*)(src_d + win_base + 48u)));
                        out_n += win_len;
                    }
                    else
                    {
                        out_n = wf_pp_spill_run_cold(eng, win_base, win_len, out_n);
                        if (eng->pp_p2_state.spilled)
                        {
                            out_cap_eff = 0u;
                        }
                    }
                    in_i = win_end;
                    continue;
                }

                for (;;)
                {
                    const uint32_t target = (m_left != 0u) ? (win_base + (uint32_t)_tzcnt_u64(m_left)) : win_end;
                    const uint32_t n = target - in_i;
                    if (n != 0u)
                    {
                        if (BUSTER_LIKELY(out_n + n <= out_cap_eff))
                        {
                            // Unconditional 32-token copy + rare >32 tail (#5101: avoids 50/50 n<=16 branch!)
                            _mm256_storeu_si256((__m256i*)(out_k + out_n), _mm256_loadu_si256((const __m256i*)(src_k + in_i)));
                            _mm512_storeu_si512((void*)(out_d + out_n), _mm512_loadu_si512((const void*)(src_d + in_i)));
                            _mm512_storeu_si512((void*)(out_d + out_n + 16u), _mm512_loadu_si512((const void*)(src_d + in_i + 16u)));
                            if (BUSTER_UNLIKELY(n > 32u))
                            {
                                _mm256_storeu_si256((__m256i*)(out_k + out_n + 32u), _mm256_loadu_si256((const __m256i*)(src_k + in_i + 32u)));
                                _mm512_storeu_si512((void*)(out_d + out_n + 32u), _mm512_loadu_si512((const void*)(src_d + in_i + 32u)));
                                _mm512_storeu_si512((void*)(out_d + out_n + 48u), _mm512_loadu_si512((const void*)(src_d + in_i + 48u)));
                            }
                            out_n += n;
                        }
                        else
                        {
                            out_n = wf_pp_spill_run_cold(eng, in_i, n, out_n);
                            if (eng->pp_p2_state.spilled)
                            {
                                out_cap_eff = 0u;
                            }
                        }
                        in_i = target;
                    }
                    if (m_left == 0u)
                    {
                        break;
                    }
                    const uint32_t mac_id = src_d[in_i];
                    uint64_t mf64 = 0u;
                    memcpy(&mf64, &mac_fast_id[mac_id], sizeof(mf64));
                    const uint32_t tag = (uint32_t)(uint8_t)mf64;
                    if (BUSTER_LIKELY((tag - 2u) <= 1u))
                    {
                        const uint32_t td = (uint32_t)(mf64 >> 32);
                        const uint32_t check_id = (tag == 3u) ? td : 0u;
                        if (BUSTER_LIKELY(out_n < out_cap_eff && !wf_pp_id_is_macro_bit(eng, check_id)))
                        {
                            const uint8_t tk = (uint8_t)(mf64 >> 8);
                            out_k[out_n] = tk;
                            out_d[out_n] = td;
                            if (BUSTER_UNLIKELY(tk == WF_TOK_FLOAT))
                            {
                                tile->saw_float = true;
                            }
                            wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);
                            out_n += 1u;
                            in_i += 1u;
                            m_left &= m_left - 1u;
                            continue;
                        }
                    }
                {"""

P2_TAIL_OLD = """                        in_i = next_i;
                    }
                }
            }"""

P2_TAIL_NEW = """                        in_i = next_i;
                    }
                }
                    if (finished || in_i >= win_end)
                    {
                        break;
                    }
                    m_left &= (~UINT64_C(0) << (in_i - win_base));
                }
            }"""

# Note: in P2, inside the inner dispatch block, `const uint32_t tag` is already defined outside `{`, so remove duplicate shadowing warning or rename
P2_TAG_OLD = """                    const uint32_t tag = (uint32_t)(uint8_t)mf64;
                    bool handled = false;"""
P2_TAG_NEW = """                    bool handled = false;"""

for name, do_p1, do_p2 in [
    ("src-p1-inplace", True, False),
    ("src-p2-5222", False, True),
    ("src-p3-combined", True, True),
]:
    dst = root / name
    if dst.exists():
        shutil.rmtree(dst)
    shutil.copytree(src_base, dst)
    if do_p1:
        patch_file(dst, "src/buster/compiler/c_wavefront.c", [P1_WAVEFRONT])
        patch_file(dst, "src/buster/compiler/c_wavefront_pp.c", [P1_EXPAND_TILE])
    if do_p2:
        patch_file(dst, "src/buster/compiler/c_wavefront_pp.c", [
            ("p2_win_reuse", P2_OLD, P2_NEW),
            ("p2_dedup_tag", P2_TAG_OLD, P2_TAG_NEW),
            ("p2_win_tail", P2_TAIL_OLD, P2_TAIL_NEW),
        ])
    print(f"Generated {name}")
