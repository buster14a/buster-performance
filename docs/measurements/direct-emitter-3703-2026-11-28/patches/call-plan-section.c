// #3703: the plan of function type CIDX (FN), made at its first call: each parameter's place as fval_emit_call's
// classification gives a converted argument of the parameter's type, unusable where that classification depends on
// more than the parameter types (a record parameter or result, an unsupported type, an old-style function). A plan
// that doesn't fit the tables is unusable too, and its calls classify each argument as before.
static const FastCallPlan fast_call_plan_unusable = { 0 };

static __attribute__((cold, noinline)) const FastCallPlan* fast_cc_make_call_plan(FastCCState* cc, uint32_t cidx, const FastComplexType* fn)
{
    static const uint8_t abi_gp[6] = { FREG_RDI, FREG_RSI, FREG_RDX, FREG_RCX, FREG_R8, FREG_R9 };
    const FastCallPlan* result = &fast_call_plan_unusable;
    if (cc->call_plan_of == NULL)
    {
        cc->call_plan_cap = 4096u;
        cc->call_slot_cap = 16384u;
        cc->call_plan_of = (uint32_t*)fast_arena_alloc(cc->arena, (uint64_t)cc->ctype_cap * sizeof(uint32_t), 64);
        cc->call_plans = (FastCallPlan*)fast_arena_alloc(cc->arena, (uint64_t)cc->call_plan_cap * sizeof(FastCallPlan), 64);
        cc->call_slots = (FastCallSlot*)fast_arena_alloc(cc->arena, (uint64_t)cc->call_slot_cap * sizeof(FastCallSlot), 64);
        if (cc->call_plan_of == NULL || cc->call_plans == NULL || cc->call_slots == NULL)
        {
            cc->call_plan_cap = 0;
            cc->call_slot_cap = 0;
        }
    }
    if (cc->call_plan_count < cc->call_plan_cap && fn->count <= cc->call_slot_cap - cc->call_slot_count)
    {
        const uint32_t index = cc->call_plan_count;
        FastCallPlan* plan = cc->call_plans + index;
        FastCallSlot* slots = cc->call_slots + cc->call_slot_count;
        const FastType ret_t = ftype_unqual(fn->inner);
        uint32_t usable = (uint32_t)(fn->is_oldstyle == 0) & (uint32_t)!ftype_is_record(ret_t) & (uint32_t)(fn->count <= 64u);
        uint32_t gp_idx = 0;
        uint32_t fp_idx = 0;
        int32_t stk_cur = 0;
        uint32_t kinds = 0;
        for (uint32_t i = 0; i < fn->count && usable != 0; i += 1)
        {
            const FastType pt = ftype_unqual(cc->param_types[fn->start + i]);
            const bool is_float = ftype_is_float(pt);
            usable &= (uint32_t)!ftype_is_record(pt) & (uint32_t)!ftype_is_unsupported(pt);
            slots[i] = (FastCallSlot){
                .param = pt,
                .is_float = (uint8_t)is_float,
            };
            if (is_float && fp_idx < 8u)
            {
                slots[i].kind = 2u;
                slots[i].reg = (uint8_t)fp_idx;
                fp_idx += 1u;
            }
            else if (!is_float && gp_idx < 6u)
            {
                slots[i].kind = 1u;
                slots[i].reg = abi_gp[gp_idx];
                gp_idx += 1u;
            }
            else
            {
                slots[i].kind = 5u;
                slots[i].stk_off = stk_cur;
                stk_cur += 8;
            }
            kinds |= 1u << slots[i].kind;
        }
        *plan = (FastCallPlan){
            .cidx = cidx,
            .first = cc->call_slot_count,
            .usable = (uint8_t)usable,
            .gp_count = (uint8_t)gp_idx,
            .fp_count = (uint8_t)fp_idx,
            .kinds = (uint8_t)kinds,
            .stk_bytes = stk_cur,
        };
        cc->call_plan_of[cidx] = index;
        cc->call_plan_count = index + 1u;
        cc->call_slot_count += fn->count;
        result = plan;
    }
    return result;
}

// The plan of function type CIDX: call_plan_of isn't cleared, so an entry names CIDX's plan only where that plan says
// so.
static inline __attribute__((always_inline)) const FastCallPlan* fast_cc_call_plan(FastCCState* cc, uint32_t cidx, const FastComplexType* fn)
{
    const FastCallPlan* plan = NULL;
    if (cc->call_plan_of != NULL)
    {
        const uint32_t index = cc->call_plan_of[cidx];
        if (index < cc->call_plan_count && cc->call_plans[index].cidx == cidx)
        {
            plan = cc->call_plans + index;
        }
    }
    if (plan == NULL)
    {
        plan = fast_cc_make_call_plan(cc, cidx, fn);
    }
    return plan;
}

