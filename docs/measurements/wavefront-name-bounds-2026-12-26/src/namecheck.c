// Check production vector classification against the language byte sets and constructed name lengths.
#define BUSTER_WF_ENABLE_TRACE 0
#include <buster/compiler/c_wavefront.c>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    uint8_t bytes[64 + 512 + 64];
    unsigned failures = 0u;
    for (unsigned start = 0; start < 256; ++start)
    {
        for (unsigned lane = 0; lane < 64; ++lane)
        {
            bytes[lane] = (uint8_t)(start + lane);
        }
        const __m512i v = _mm512_loadu_si512(bytes);
        const uint64_t names = wf_name_mask(v);
        const uint64_t heads = wf_name_start_mask(v);
        for (unsigned lane = 0; lane < 64; ++lane)
        {
            const unsigned c = bytes[lane];
            const unsigned first = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' || c == '$';
            const unsigned any = first || (c >= '0' && c <= '9');
            failures += ((heads >> lane) & 1u) != first || ((names >> lane) & 1u) != any;
        }
    }

    unsigned cases = 0u;
    for (uint32_t lane = 0; lane < 64; ++lane)
    {
        memset(bytes, 'x', sizeof(bytes));
        for (uint32_t n = 1u; n <= 512u; ++n)
        {
            uint32_t end = lane + n;
            bytes[end] = (uint8_t)(n % 2 ? '+' : (128u + (n / 2u) % 128u));
            failures += wf_name_end_padded(bytes, lane, end + 1u) != end;
            failures += wf_scan_ident_end(bytes, lane, end + 1u) != end;
            bytes[end] = (uint8_t)"$A9z_"[n % 5];
            failures += wf_name_end_padded(bytes, lane, end) != end;
            failures += wf_scan_ident_end(bytes, lane, end) != end;
            cases += 4;
        }
    }
    unsigned lines = 0u;
    for (unsigned nl = 0; nl <= 64u; ++nl)
    {
        for (unsigned backslash = 0; backslash <= 64u; ++backslash)
        {
            if (nl == backslash && nl != 64u)
            {
                continue;
            }
            const uint64_t n = nl == 64u ? 0u : (UINT64_C(1) << nl);
            const uint64_t b = backslash == 64u ? 0u : (UINT64_C(1) << backslash);
            const unsigned expected = nl < backslash;
            failures += wf_newline_before_backslash(n, b) != expected;
            const uint64_t later = ((n | b) > (UINT64_MAX >> 1)) ? 0 : (0u - ((n | b) << 1));
            const uint64_t odd = UINT64_C(0xaaaaaaaaaaaaaaaa);
            failures += wf_newline_before_backslash(n | (later & odd), b | (later & ~odd)) != expected;
            lines += 2u;
        }
    }
    printf("%u line masks, ", lines);
    printf("256 bytes in all 64 lanes, %u bounded scans, %u failures\n", cases, failures);
    return failures != 0u;
}
