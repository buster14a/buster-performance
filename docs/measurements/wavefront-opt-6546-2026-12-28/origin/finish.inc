// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifdef ORIGIN_REPORT
{
    for (unsigned bit = 1u; bit <= 16u; bit *= 2u)
    {
        unsigned all = 0u, both = 0u, full = 0u, result = 0u, read = 0u;
        for (unsigned id = 1u; id <= eng->ident_count; id += 1u)
        {
            if (trial_state[id] == bit)
            {
                all += 1u;
                both += trial_both[id] == 3u;
                full += trial_full[id];
                result += trial_full[id] == 0u && trial_result[id] != 0u;
                read += trial_prototype[id] != 0u && trial_read[trial_prototype[id]];
            }
        }
        fprintf(stderr, "origin %u %u %u %u %u %u\n", bit, all, both, full, result, read);
    }
}
#endif
