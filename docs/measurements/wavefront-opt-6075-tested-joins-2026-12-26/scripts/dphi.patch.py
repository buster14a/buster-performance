# plants a check of the list of blocks with direct phis at the end of each function: every block with some is in it once, unless it overflowed
import sys
p=sys.argv[1]+'/src/buster/compiler/c_wavefront_opt_ir.c'; s=open(p).read()
a='''                            // Re-order direct PHI2 operands if block permutation flipped the two predecessor ordinals.
'''
assert s.count(a)==1
s=s.replace(a,'''                            {
                                static uint32_t dp_full, dp_flip, dp_stale, dp_most;
                                uint32_t sum = 0u, live = 0u;
                                for (uint32_t bb = 0u; bb < b->block_count && b->total_direct_phis != 0u; bb += 1u)
                                {
                                    const uint32_t c = b->bb_direct_phi_cnt[bb];
                                    uint32_t in = 0u;
                                    for (uint32_t i = 0u; i < b->direct_phi_bb_cnt && b->direct_phi_bb_cnt <= 64u; i += 1u) in += b->direct_phi_bbs[i] == bb;
                                    sum += c; live += c != 0u;
                                    if (b->direct_phi_bb_cnt <= 64u && c != 0u && in != 1u) { fprintf(stderr, "DPHI: block %u with %u phis is in the list %u times\\n", bb, c, in); abort(); }
                                    if (c != 0u)
                                    {
                                        const uint32_t nbb = old_to_new != NULL ? old_to_new[bb] : bb;
                                        if (nbb < nb && fn->blocks[nbb].pred_count != 2u && fn->blocks[nbb].pred_count != 0u) { fprintf(stderr, "DPHI: block %u has %u ways in\\n", bb, fn->blocks[nbb].pred_count); abort(); }
                                    }
                                }
                                if (sum != b->total_direct_phis) { fprintf(stderr, "DPHI: %u phis, counted %u\\n", b->total_direct_phis, sum); abort(); }
                                dp_full += b->total_direct_phis != 0u && b->direct_phi_bb_cnt > 64u; dp_flip += b->total_direct_phis != 0u && emit_ord != NULL;
                                dp_stale += b->total_direct_phis != 0u && b->direct_phi_bb_cnt <= 64u && b->direct_phi_bb_cnt != live;
                                if (live > dp_most) dp_most = live;
                                if (getenv("DPHI")) fprintf(stderr, "DPHI: so far %u functions over the list, %u out of order, %u with stale entries, at most %u blocks\\n", dp_full, dp_flip, dp_stale, dp_most);
                            }
'''+a)
s=s.replace('#include "','#include <stdlib.h>\n#include <stdio.h>\n#include "',1) if '#include <stdlib.h>' not in s else s
open(p,'w').write(s)
