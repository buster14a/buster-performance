import sys
R=sys.argv[1]; B=R+'/src/buster/compiler/'
def load(p):
    global s,P
    P=B+p; s=open(P).read()
def save(): open(P,'w').write(s)
def r(a,b,n=1):
    global s
    c=s.count(a); assert c==n,(P,c,a[:200]); s=s.replace(a,b)
load('c_wavefront_type.c')
r('''    uint32_t arrays = 0u;
    WfType result = wf_type_innermost(eng, whole, UINT32_MAX, &arrays);
    const WfTypeRowKind kind = wf_type_kind(eng, result);
''','''    uint32_t arrays = 0u;
    WfType result = BUSTER_UNLIKELY(wf_type_is_array(whole)) ? wf_type_innermost(eng, whole, UINT32_MAX, &arrays) : whole;
    const WfTypeRowKind kind = wf_type_kind(eng, result);
''')
r("    return wf_type_pack(wf_type_array_rebuild(eng, whole, arrays, result));\n","    return wf_type_pack(BUSTER_UNLIKELY(arrays != 0u) ? wf_type_array_rebuild(eng, whole, arrays, result) : result);\n")
r('''        wf_check_element_cold(eng, element);
        const WfTypeRow array = {''','''        // Only an open enum's word is a struct's, and only an aligned type can have more alignment than its size.
        if (BUSTER_UNLIKELY((word_of & BUSTER_WF_TY_STRUCT) != 0u || wf_type_row_is_layered(eng, element.code)))
        {
            wf_check_element_cold(eng, element);
        }
        const WfTypeRow array = {'''.replace('word_of','element.word'))
save()
load('c_wavefront_lower.c')
r('''    if ((lty & BUSTER_WF_TY_STRUCT) != 0u && (lty & BUSTER_WF_TY_PTR_MASK) == 0u && !wf_type_complete(eng, wf_type_make(lty, 0u)) && wf_checks_on(eng))
''','''    const bool record = (lty & BUSTER_WF_TY_STRUCT) != 0u && (lty & BUSTER_WF_TY_PTR_MASK) == 0u;
    if (record && wf_ty_may_be_incomplete(lty, wf_type_byte_size(eng, lty)) && !wf_type_complete(eng, wf_type_make(lty, 0u)) && wf_checks_on(eng))
''')
r('''        result = wf_val_pack(0u, 0u, lty, 0);
    }
    else if ((lty & BUSTER_WF_TY_STRUCT) != 0u && (lty & BUSTER_WF_TY_PTR_MASK) == 0u)
    {
        WfVal src = rhs;
''','''        result = wf_val_pack(0u, 0u, lty, 0);
    }
    else if (record)
    {
        WfVal src = rhs;
''')
save()
load('c_wavefront_type.c')
r('''    bool ok = true;
    if (void_a || void_b)
    {
        *out = wf_type_make(wf_ty_void(), 0u);
    }
    else if (record_a || record_b)
''','''    // Pointers whose types differ in what qualifies the target at most, as most do: `char *` and `const char *`.
    const bool near = pa && ta.word == tb.word && (((ta.code ^ tb.code) & ~wf_type_code_pointer(BUSTER_WF_TYPE_OWN)) | (ta.code & BUSTER_WF_TYPE_ROW)) == 0u;
    bool ok = true;
    if (near)
    {
        *out = wf_type_make(ta.word, ta.code | tb.code);
    }
    else if (void_a || void_b)
    {
        *out = wf_type_make(wf_ty_void(), 0u);
    }
    else if (record_a || record_b)
''')
save()
load('c_wavefront_lower.c')
r('''    const WfType both = wf_type_compatible(eng, before, now) ? wf_type_composite(eng, before, now) : other;
''','''    WfType both = other;
    if (before.code == now.code && wf_type_is_array(before) && wf_type_is_array(now) &&
        eng->arr_info[wf_ty_arr_id(before.word)].elem_type == eng->arr_info[wf_ty_arr_id(now.word)].elem_type && !wf_type_array_is_counted(eng, before))
    {
        // `extern int x[]; int x[3];`, as most are.
        both = now;
    }
    else if (wf_type_compatible(eng, before, now))
    {
        both = wf_type_composite(eng, before, now);
    }
''')
save()
