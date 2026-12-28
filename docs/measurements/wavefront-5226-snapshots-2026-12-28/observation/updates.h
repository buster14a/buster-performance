// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

static void describe_updates(void)
{
    uint32_t plans = 0, semantic = 0, materialized = 0, indexed = 0, other = 0;
    for (unsigned k = 0; k < 2; k++)
    {
        const History* t = tables + (k ? STRUCTURE : SIGNATURE);
        for (uint32_t h = 1; h <= t->count[kept]; ++h)
        {
            Revision r = t->log[h];
            const void* before = version_at(t,r.id,r.epoch-1);
            if (!before) continue;
            const void* after = version_at(t,r.id,r.epoch);
            if (!k)
            {
                WfFnSig a,b;
                memcpy(&a,before,sizeof(a)); memcpy(&b,after,sizeof(b));
                if (!memcmp(a.param_words,b.param_words,sizeof(a.param_words)) &&
                    a.ext_off == b.ext_off && a.nparams == b.nparams &&
                    !((a.abi_meta ^ b.abi_meta)&BUSTER_WF_SIG_META_VARIADIC)) plans++;
                else semantic++;
            }
            else
            {
                WfStructInfo a,b;
                memcpy(&a,before,sizeof(a)); memcpy(&b,after,sizeof(b));
                if (a.has_lazy && !b.has_lazy) materialized++;
                else
                {
                    a.overlap_flags |= BUSTER_WF_STRUCT_MEMBERS_INDEXED;
                    if (!memcmp(&a,&b,sizeof(a))) indexed++;
                    else other++;
                }
            }
        }
    }
    printf("retained_updates signature_plans_only=%u signature_other=%u structs_lazy=%u structs_index_only=%u structs_other=%u\n",
           plans,semantic,materialized,indexed,other);
}
