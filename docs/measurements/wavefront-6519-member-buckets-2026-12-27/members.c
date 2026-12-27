// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// White-box stress test of the actual 0C unity build. The directory is private
// to the engine. A warm reset clears the backing slots, retaining the bijection.
#define BUSTER_WF_ENABLE_TRACE 0
#include <buster/compiler/c_wavefront.c>
#include <assert.h>

static uint32_t keys[BUSTER_WF_MEMB_SETS][5];
static uint32_t have[BUSTER_WF_MEMB_SETS];
static WfEngine other;

static void make_keys(void)
{
    for (uint32_t id = 1u; id < BUSTER_WF_MAX_IDENTS; id += 1u)
    {
        const uint32_t k = (2u << 19) | id;
        const uint32_t bucket = (k * UINT32_C(0x9e3779b1)) >> (32u - BUSTER_WF_MEMB_SHIFT);
        if (have[bucket] < 5u)
        {
            keys[bucket][have[bucket]] = k;
            have[bucket] += 1u;
        }
    }
    for (uint32_t i = 0u; i < BUSTER_WF_MEMB_SETS; i += 1u)
    {
        assert(have[i] == 5u);
    }
}

static void probe(WfEngine* e, uint32_t key, uint32_t offset, uint32_t field)
{
    uint32_t got = UINT32_MAX;
    const WfVal a = wf_member_lookup_l2(e, key);
    const WfVal b = wf_member_lookup_l2_fi(e, key, &got);
    if (a != b || got != field || wf_val_disp(b) != (int32_t)offset)
    {
        fprintf(stderr, "key %u, structs %u, sets %u, flags %u, offset %d (%u), field %u (%u)\n", key, e->struct_count, e->member_next, e->structs[2].overlap_flags, wf_val_disp(b), offset, got, field);
    }
    assert(a == b && got == field && wf_val_disp(b) == (int32_t)offset);
}

static void check_empty(const WfEngine* e)
{
    const WfMemberSet empty = { 0 };
    for (uint32_t i = 0u; i < BUSTER_WF_MEMB_SETS; i += 1u)
    {
        assert(memcmp(&e->members[i], &empty, sizeof(empty)) == 0);
    }
    assert(e->memb_dirty_count == 0u);
}

static void check_undo(WfEngine* e)
{
    const uint32_t last = BUSTER_WF_MEMB_MASK;
    const uint32_t ty = wf_ty_scalar(2u, false);
    assert(e->member_order != NULL && e->member_next == 0u);
    check_empty(e);
    for (uint32_t i = 0u; i < BUSTER_WF_MEMB_SETS; i += 1u)
    {
        assert(wf_member_probe(e, i) == NULL);
    }
    probe(e, 27u, 0u, 0u);
    assert(e->member_next == 0u);
    for (uint32_t w = 0u; w < 4u; w += 1u)
    {
        assert(wf_member_hash_insert_cold(e, keys[last][w], w, ty, w + 1u));
    }
    assert(e->member_order[last] == 1u && e->memb_dirty_sets[0] == 0u);
    assert(wf_member_hash_insert_cold(e, keys[last][1], 70u, ty, 71u));
    probe(e, keys[last][1], 70u, 71u);
    assert(e->member_next == 1u);

    // Drive the real undo log and rollback even though the CLI keeps
    // preamble batches on the direct path. A fifth collision wraps to zero.
    WfPrePool* const pool = wf_pre_pool_get_cold(e);
    assert(pool != NULL);
    e->last_pre_ent = &pool->entries[0];
    wf_pre_snapshot_sticky_hwm_cold(e, pool, true);
    for (uint32_t reset = 0u; reset < 16u; reset += 1u)
    {
        assert(wf_member_hash_insert_cold(e, keys[last][4], 85u, ty, 86u));
        assert(e->member_order[0] == 2u && e->memb_dirty_sets[1] == 1u);
        assert(pool->sticky.post_memb_cnt == 1u && pool->sticky.post_memb_slots[0] == 4u);
        probe(e, keys[last][4], 85u, 86u);
        wf_engine_reset_sticky_cold(e, pool, e->last_pre_ent, false, 0u);
        assert(e->memb_dirty_count == 1u && e->members[1].full_key[0] == 0u);
        probe(e, keys[last][1], 70u, 71u);
        probe(e, keys[last][4], 0u, 0u);
        assert(e->member_next == 2u);
    }
    assert(wf_member_hash_insert_cold(e, keys[last][1], 72u, ty, 73u));
    assert(e->pre_sticky_tainted);
    e->last_pre_ent = NULL;
    wf_engine_reset_warm(e);
    check_empty(e);
}

static void check_saturation(WfEngine* e)
{
    const uint32_t ty = wf_ty_scalar(2u, false);
    for (uint32_t i = 0u; i < BUSTER_WF_MEMB_SETS; i += 1u)
    {
        const uint32_t bucket = (i * 53u) & BUSTER_WF_MEMB_MASK;
        for (uint32_t w = 0u; w < 4u; w += 1u)
        {
            const uint32_t fi = 4u * bucket + w + 1u;
            assert(wf_member_hash_insert_cold(e, keys[bucket][w], 4u * fi, ty, fi));
        }
    }
    assert(e->member_next == BUSTER_WF_MEMB_SETS && e->memb_dirty_count == 2049u);
    for (uint32_t b = 0u; b < BUSTER_WF_MEMB_SETS; b += 1u)
    {
        for (uint32_t w = 0u; w < 4u; w += 1u)
        {
            const uint32_t fi = 4u * b + w + 1u;
            probe(e, keys[b][w], 4u * fi, fi);
        }
    }
    const uint32_t extra = keys[301][4];
    assert(!wf_member_hash_insert_cold(e, extra, 777u, ty, 1u));
    assert(e->memb_dirty_count == BUSTER_WF_MEMB_SATURATED);
    e->struct_count = 2u;
    e->struct_field_count = 1u;
    e->structs[2].first_field = 1u;
    e->structs[2].complete = 1u;
    e->structs[2].overlap_flags = BUSTER_WF_STRUCT_MEMBERS_INDEXED;
    e->struct_fields[1].field_id = extra & 0x7ffffu;
    e->struct_fields[1].field_type = ty;
    e->struct_fields[1].byte_off = 777u;
    e->struct_fields[1].next_field = 0u;
    probe(e, extra, 777u, 1u);
    assert(!e->failed);
    wf_engine_reset_warm(e);
    check_empty(e);
    for (uint32_t i = 0u; i < 32u; i += 1u)
    {
        const uint32_t b = i * 139u;
        assert(wf_member_hash_insert_cold(e, keys[b][0], 33u, ty, 45u));
        probe(e, keys[b][0], 33u, 45u);
        wf_engine_reset_warm(e);
        assert(e->memb_dirty_count == 0u && e->member_next == BUSTER_WF_MEMB_SETS);
        probe(e, keys[b][0], 0u, 0u);
    }
    check_empty(e);
}

int main(int argc, char** argv)
{
    assert(argc == 2);
    make_keys();
#if BUSTER_COMPACT
    WfEngine* const e = &unit_image.root;
#else
    static WfEngine root;
    WfEngine* const e = &root;
#endif
    const uint32_t mode = strcmp(argv[1], "small") == 0 ? BUSTER_WF_INIT_SMALL_UNIT : BUSTER_WF_INIT_MEDIUM_UNIT;
    assert(wf_engine_init_ex(e, BUSTER_WF_SLAB_BYTES, mode | BUSTER_WF_INIT_ALREADY_ZERO));
    check_undo(e);
    check_saturation(e);
    wf_engine_destroy(e);

    const uint32_t direct[] = {
        BUSTER_WF_INIT_BATCH,
        BUSTER_WF_INIT_LARGE_SINGLE,
        BUSTER_WF_INIT_UNITY,
        BUSTER_WF_INIT_MEDIUM_UNIT | BUSTER_WF_INIT_DENSE_TILE,
    };
    for (uint32_t i = 0u; i < sizeof(direct) / sizeof(direct[0]); i += 1u)
    {
        assert(wf_engine_init_ex(&other, BUSTER_WF_SLAB_BYTES, direct[i]));
        assert(other.member_order == NULL);
        assert(wf_member_probe(&other, 123u) == &other.members[123]);
        wf_engine_destroy(&other);
    }
    printf("%s PASS, 8192 sets, 32768 lanes, wrap, update, undo, saturation, list fallback, resets, direct tiers\n", argv[1]);
    return 0;
}
