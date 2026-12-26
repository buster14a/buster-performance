// Check the production functions with constructed inputs and explicit sets of required results.
// The reference is the set of prefix pairs and marker positions put into the input, without a second scanner.
#define BUSTER_WF_ENABLE_TRACE 0
#include <buster/compiler/c_wavefront.c>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    uint8_t expected[256][256] = { { 0 } };
    for (unsigned j = 0u; j < 256u; ++j)
    {
        expected['\v'][j] = 4;
        expected['\f'][j] = 4;
        expected['/'][j] = 4;
        expected['\\'][j] = 4;
    }
    expected['e']['n'] = 1;
    expected['e']['l'] = 1;
    expected['e']['\\'] = 1;
    expected['i']['f'] = 2;
    expected['i']['\\'] = 2;
    uint8_t block[256] = { 0 };
    unsigned long long required = 0, pairs = 0, layouts = 0;
    for (unsigned i = 0u; i < 256u; ++i)
    {
        for (unsigned j = 0u; j < 256u; ++j)
        {
            block[0] = (uint8_t)i;
            block[1] = (uint8_t)j;
            if (wf_skip_prefix(block) != expected[i][j])
            {
                abort();
            }
            ++pairs;
            if (expected[i][j] == 0u && i != ':')
            {
                continue;
            }
            ++required;
            for (unsigned gap = 0u; gap <= 65u; ++gap)
            {
                for (unsigned p = 0u; p < 64u; ++p)
                {
                    memset(block, ' ', sizeof(block));
                    block[p] = i == ':' ? '%' : '#';
                    for (unsigned k = 0u; k < gap; k += 2u)
                    {
                        block[p + 1u + k] = '\t';
                    }
                    block[p + 1u + gap] = (uint8_t)i;
                    block[p + 2u + gap] = (uint8_t)j;
                    uint64_t markers = UINT64_C(1) << p;
                    if (p >= 2u)
                    {
                        // A prior marker whose reaches must stop before ours.
                        block[0] = '#';
                        markers |= 1u;
                    }
                    if (p + gap + 3u < 64u)
                    {
                        block[p + gap + 3u] = '#';
                        markers |= UINT64_C(1) << (p + gap + 3u);
                    }
                    const uint64_t names = wf_skip_name_candidates(block, markers);
                    const unsigned bit = p + gap < 63u ? p + gap : 63u;
                    const uint64_t target = UINT64_C(1) << bit;
                    if (!(names & target) || 63u - _lzcnt_u64(markers & _blsmsk_u64(target)) != p)
                    {
                        abort();
                    }
                    ++layouts;
                }
            }
        }
    }
    // No other byte value may admit an "if" behind an apparent blank.
    for (unsigned i = 0u; i < 256u; ++i)
    {
        block[0] = '#';
        block[1] = (uint8_t)i;
        block[2] = 'i';
        block[3] = 'f';
        const uint64_t names = wf_skip_name_candidates(block, 1u);
        if (((names & 2u) != 0u) != (i == ' ' || i == '\t'))
        {
            abort();
        }
    }
    printf("pairs=%llu required=%llu placements=%llu blank_bytes=256 ok\n", pairs, required, layouts);
    return 0;
}
