import sys
R=sys.argv[1]; B=R+'/src/buster/compiler/'
def load(p):
    global s,P
    P=B+p; s=open(P).read()
def save(): open(P,'w').write(s)
def r(a,b,n=1):
    global s
    c=s.count(a); assert c==n,(P,c,a[:200]); s=s.replace(a,b)
load('c_wavefront_base.h')
r("    WF_PHRASE_MEMBER = 4u, // of a struct or union: `unsigned int n ;`, which at file scope is left to the general reading\n","")
r('''// Whole-compiler persistent state (all large buffers live in WfSlab; hot ring stays in L1D).
typedef struct WfEngine WfEngine;
''','''#define BUSTER_WF_MEMBER_SHAPES 64u

// A plain member of a struct or union, such as `unsigned int n;`, `T n;` or `const struct T* n;`, by its token kinds: where its
// type comes from and what is made of it. The masks are all ones or 0, so that members of any shape run the same instructions.
typedef struct WfMemberShape WfMemberShape;
struct WfMemberShape
{
    uint64_t kinds; // up to and with the `;`, 0 behind it
    uint32_t type;  // built-in: the finished word, else 0
    uint32_t named; // the type is a typedef's
    uint32_t tagged; // the type is a tag's
    uint32_t star;  // it is a pointer to that name's type
    uint16_t code;  // a built-in type's code, or the qualifiers in front of the name
    uint8_t type_at;
    uint8_t stop; // the `;`, or 0 if it is no plain member
} __attribute__((aligned(32)));

// Whole-compiler persistent state (all large buffers live in WfSlab; hot ring stays in L1D).
typedef struct WfEngine WfEngine;
''')
r('''    uintptr_t stack_base;
    uintptr_t stack_room;
''','''    uintptr_t stack_base;
    uintptr_t stack_room;
    // What the tokens of a struct's member mean, in any unit (wf_fs_member). At the tail so no hot field moves.
    WfMemberShape member_shapes[BUSTER_WF_MEMBER_SHAPES];
''')
save()
load('c_wavefront_decl_phrase.c')
r('''            else if (f.ok && before && last == WF_TOK_SEMI && (f.words >> WF_FS_WORD_STORAGE) == 0u)
            {
                e->use = WF_PHRASE_MEMBER;
            }
''','')
i=s.index("// Reads the member that starts at p if it is a plain one: alone"); j=s.index("\n}\n",i)+3
s=s[:i]+'''// Remembers in e what the member with the token kinds in key is, if it is a plain one: a built-in type as wf_fs_read_phrase reads
// it, or `const`, `struct` or `union`, one name and a star, each at most once and in this order.
BUSTER_WF_WARM
static void wf_fs_learn_member(uint64_t key, WfMemberShape* e)
{
    const __m128i k = _mm_cvtsi64_si128((long long)key);
    const uint32_t stop = (63u - (uint32_t)_lzcnt_u64(key | 1u)) / 8u;
    const uint32_t name = (1u << stop) >> 1;
    const uint32_t names = _mm_cmpeq_epi8_mask(k, _mm_set1_epi8((char)WF_TOK_IDENT));
    const uint32_t before = names & (name - 1u);
    *e = (WfMemberShape){
        .kinds = key,
    };
    const bool member = (uint8_t)(key >> (8u * stop)) == WF_TOK_SEMI && (names & name & ~1u) != 0u;
    if (member && before == 0u)
    {
        const WfFsPhrase f = wf_fs_read_phrase(key, stop - 1u, 0u, 0u);
        if (f.ok && (f.words >> WF_FS_WORD_STORAGE) == 0u)
        {
            e->type = f.type.word;
            e->code = f.type.code;
            e->stop = (uint8_t)stop;
        }
    }
    else if (member)
    {
        const uint32_t stars = _mm_cmpeq_epi8_mask(k, _mm_set1_epi8((char)WF_TOK_STAR));
        const uint32_t consts = _mm_cmpeq_epi8_mask(k, _mm_set1_epi8((char)WF_TOK_KW_CONST));
        const uint32_t tags = _mm_cmpeq_epi8_mask(k, _mm_set1_epi8((char)WF_TOK_KW_STRUCT)) | _mm_cmpeq_epi8_mask(k, _mm_set1_epi8((char)WF_TOK_KW_UNION));
        const uint32_t each = (uint32_t)(consts != 0u) + (uint32_t)(tags != 0u) + (uint32_t)(stars != 0u) + 2u;
        // As many tokens as kinds of token, so none is there twice, and in order.
        if (each == stop && (consts | tags | before | stars) == name - 1u && consts <= 1u && (tags == 0u || tags << 1 == before) && (stars == 0u || before << 1 == stars))
        {
            e->named = tags == 0u ? UINT32_MAX : 0u;
            e->tagged = tags != 0u ? UINT32_MAX : 0u;
            e->star = stars != 0u ? UINT32_MAX : 0u;
            e->code = consts != 0u ? BUSTER_WF_TYPE_CONST : 0u;
            e->type_at = (uint8_t)_tzcnt_u32(before);
            e->stop = (uint8_t)stop;
        }
    }
}

// Reads the member that starts at p if it is a plain one: alone in its declaration, with a type that has its own word's
// alignment, and without attributes. Most of a header's are, in any order of shapes and types, which no predictor learns: so
// every kind of type is worked out and the masks choose.
static inline __attribute__((always_inline)) bool wf_fs_member(WfEngine* eng, const uint8_t* kinds, const uint32_t* datas, uint32_t p, uint32_t limit, WfFsMember* out)
{
    const uint64_t eight = (uint64_t)_mm_cvtsi128_si64(_mm_loadl_epi64((const void*)(kinds + p)));
    const uint32_t semis = _mm_cmpeq_epi8_mask(_mm_cvtsi64_si128((long long)eight), _mm_set1_epi8((char)WF_TOK_SEMI));
    const uint64_t key = _bzhi_u64(eight, 8u * _tzcnt_u32(semis | 0x80u) + 8u);
    WfMemberShape* const e = &eng->member_shapes[_mm_crc32_u64(0u, key) & (BUSTER_WF_MEMBER_SHAPES - 1u)];
    if (BUSTER_UNLIKELY(e->kinds != key))
    {
        wf_fs_learn_member(key, e);
    }
    // The name's typedef or tag. Name 0 is bound to nothing, and a tag that has no struct yet declares one.
    const uint32_t id = datas[p + e->type_at] & (e->named | e->tagged);
    const WfBind bind = eng->binds[id];
    const uint32_t alias = wf_val_type(bind);
    const uint32_t sid = wf_tag_struct_sid_value(eng->tag_struct_id[id]);
    const uint32_t is_alias = (uint32_t)(wf_bind_sym_kind(bind) == WF_SYM_TYPEDEF) & (uint32_t)!wf_bind_typedef_is_aligned(bind);
    const uint32_t base = e->type | (alias & e->named) | ((BUSTER_WF_TY_STRUCT | (sid << BUSTER_WF_TY_ID_SHIFT)) & e->tagged);
    const uint32_t code = e->code | (eng->ident_ty_extra[id] & BUSTER_WF_TYPE_CODE_MASK & e->named);
    // The pointer to a plain scalar or struct, as wf_ty_ptr makes it. A type that has a row, or that isn't plain, is read in full.
    const uint32_t scalar_bits = 3u | BUSTER_WF_TY_UNSIGNED | BUSTER_WF_TY_FLOAT;
    const bool record = (base & BUSTER_WF_TY_STRUCT) != 0u;
    const uint32_t low = base & scalar_bits;
    const uint32_t pointer = 3u | BUSTER_WF_TY_UNSIGNED | (1u << BUSTER_WF_TY_PTR_SHIFT) | low | ((low & 3u) << BUSTER_WF_TY_PELEM_SHIFT) |
                             ((low & BUSTER_WF_TY_UNSIGNED) * (BUSTER_WF_TY_PUNSIGNED / BUSTER_WF_TY_UNSIGNED)) | (base & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_SID_MASK));
    const uint32_t beyond = base & ~(record ? BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_SID_MASK : scalar_bits);
    const uint32_t made = (e->star | (uint32_t)(e->code != 0u)) & e->named;
    const bool can_make = ((beyond & e->star) | (code & BUSTER_WF_TYPE_ROW & (0u - (made & 1u)))) == 0u;
    const WfType type = wf_type_make(e->star != 0u ? pointer : base, e->star != 0u ? wf_type_code_pointer((WfTypeCode)code) : code);
    // Its size and alignment: a pointer's, a scalar's or those of a struct that has been read. One without a size is empty or
    // incomplete.
    const uint32_t inner = type.word & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_PTR_MASK | BUSTER_WF_TY_ARRAY | BUSTER_WF_TY_VOID);
    const bool is_pointer = (type.word & BUSTER_WF_TY_PTR_MASK) != 0u && (type.word & BUSTER_WF_TY_ARRAY) == 0u;
    const bool is_record = inner == BUSTER_WF_TY_STRUCT;
    const bool is_scalar = (type.word & ~(scalar_bits | BUSTER_WF_TY_PUNSIGNED)) == 0u && (type.word & (BUSTER_WF_TY_FLOAT | 2u)) != BUSTER_WF_TY_FLOAT;
    const WfStructInfo* const info = &eng->structs[is_record ? (type.word & BUSTER_WF_TY_SID_MASK) >> BUSTER_WF_TY_ID_SHIFT : 0u];
    const bool is_read = is_record & !info->has_lazy & ((info->complete & 1u) != 0u) & (info->size != 0u);
    const uint32_t scalar_size = is_pointer ? 8u : 1u << (type.word & 3u);
    *out = (WfFsMember){
        .type = type,
        .size = is_record ? info->size : scalar_size,
        .align = is_record ? info->align : scalar_size,
        .name = datas[p + e->stop - 1u],
        .next = p + e->stop + 1u,
    };
    const uint32_t found = (uint32_t)((e->named | e->tagged) == 0u) | (is_alias & e->named) | ((uint32_t)(sid != 0u) & e->tagged);
    return ((uint32_t)(e->stop != 0u) & (uint32_t)(p + e->stop < limit) & found & (uint32_t)can_make & (uint32_t)(is_pointer | is_scalar | is_read)) != 0u;
}
'''+s[j:]
save()
load('c_wavefront_lower.c')
r("BUSTER_WF_WARM static bool wf_fs_member(WfEngine* eng, const uint8_t* kinds, const uint32_t* datas, uint32_t p, uint32_t limit, WfFsMember* out);\n",
  "static inline __attribute__((always_inline)) bool wf_fs_member(WfEngine* eng, const uint8_t* kinds, const uint32_t* datas, uint32_t p, uint32_t limit, WfFsMember* out);\n")
save()
