// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Passive, single-unit observer. Compile with Clang -finstrument-functions.
// Uses buster14a/buster e03e5b4b8 or 560d650c9 via -I. No engine text is changed.
#define _GNU_SOURCE
#define BUSTER_WF_ENABLE_TRACE 0
#include <buster/compiler/unit.c>
#include <buster/compiler/cli.c>
#include <assert.h>

#ifdef WATCH_ACCESSES
#ifndef BUSTER_WF_INL_IN_TILE
#error Access observation needs the separate definition emitter from revision 560d650c9
#endif
// Only instrument the engine. Observation itself must be invisible.
#pragma clang attribute push(__attribute__((no_sanitize("coverage"))), apply_to=function)
#endif

#ifdef NDEBUG
#error The research observer requires assertions
#endif

#define PASSIVE __attribute__((no_instrument_function))
enum { MAX_JOBS = 16384, MAX_MOPS = 2 * 1024 * 1024 };
typedef struct
{
    uint32_t structures;
    uint32_t fields;
    uint32_t signatures;
    uint32_t arrays;
    uint32_t identifiers;
    uint32_t strings;
    uint32_t words;
    uint32_t floats;
    uint32_t ext;
    uint32_t vectors;
} Counts;

typedef struct
{
    uint32_t suspends;
    uint32_t suspended[4];
    uint32_t resume;
    uint32_t binds;
    uint32_t tags;
    uint32_t slices[4];
    uint32_t swaps;
    uint32_t set_proto;
    uint32_t flushes;
    uint32_t discarded;
    uint32_t dead;
    uint32_t label_data;
    uint32_t structs;
    uint32_t protos;
    uint32_t arrays;
    uint32_t members;
    uint32_t extra;
    uint32_t names_at;
    uint32_t names_back;
    uint32_t finish;
    uint32_t align;
    uint32_t check;
} Events;

typedef struct
{
    uint32_t id;
    uint32_t start;
    uint32_t end;
    uint32_t tok_count;
    uint32_t params_lazy;
    uint32_t name;
    uint32_t align;
    uint32_t labels;
    uint32_t callee;
    uint32_t frame;
    uint32_t frame_fix;
    uint32_t realign;
    uint32_t defined;
    WfFnSymFixup fn;
    WfObjSym definition;
    WfObjMark obj;
    Counts counts;
    Events events;
} Observation;

static WfEngine serial;
static WfCli cli;
static Observation jobs[MAX_JOBS];
static uint64_t ops[MAX_MOPS];
static WfRawReloc raw[MAX_MOPS];
static WfObjSym requests[BUSTER_WF_MAX_SYMS];
static uint32_t op_count;
static uint32_t job_count;
static uint32_t defs_count;
static uint32_t active;
static uint32_t callbacks;
static uint32_t lazy;
static uint32_t dead_start;
static bool dead_active;
static uint32_t kept;
static uint32_t mat[256];
static uint32_t depth;
static Events events;
static bool in_hook;
static bool collecting;
static bool observing;

static Counts counts(const WfEngine* s)
{
    return (Counts){
        .structures = s->struct_count,
        .fields = s->struct_field_count,
        .signatures = s->fn_sig_count,
        .arrays = s->arr_count,
        .identifiers = s->ident_count,
        .strings = s->str_pool_used,
        .words = s->i64_count,
        .floats = s->f64_count,
        .ext = s->fn_sig_ext_used,
        .vectors = s->vec_type_count,
    };
}

static void init_writer(void);
static void inventory(const WfEngine* s);
static void check_tokens(const WfEngine* s, uint32_t id);
static void record_inputs(const WfEngine* s, uint32_t ordinal);
static void observe_tables(const WfEngine* s, uint32_t epoch);
static void save_data(const WfEngine* s, uint32_t index);
static uint32_t retained_flushes;
static uint32_t serial_waste;
static uint32_t retained_waste;
#ifdef ISOLATED_LOWERING
static void independent_lowering(const WfEngine*);
#endif

static void begin_walk(const WfEngine* s)
{
    assert(!collecting && !job_count);
    collecting = true;
    jobs[0].obj = wf_obj_mark(s);
    jobs[0].counts = counts(s);
    defs_count = s->inl_def_count;
    assert(!s->mop_count && !s->patch_count && !s->fn_fixup_count && !s->raw_reloc_count && !s->label_count);
    assert(defs_count < MAX_JOBS);
    assert(s->sym_count <= BUSTER_WF_MAX_SYMS);
    memcpy(requests, s->syms, s->sym_count*sizeof(*requests));
    init_writer();
    save_data(s,0);
    observe_tables(s,0);
    inventory(s);
#ifdef ISOLATED_LOWERING
    independent_lowering(s);
#endif
    printf("start defs=%u reverse=%u late=%u keep=%u alias=%u mops=%u labels=%u fixups=%u text=%u syms=%u rels=%u\n",
           defs_count, s->lazy_static_fns, s->redeclared_count, s->keep_fn_count, s->sym_alias_count, s->mop_count,
           s->label_count, s->fn_fixup_count, s->text_used, s->sym_count, s->reloc_count);
}

static void begin_function(const WfEngine* s)
{
    assert(!active && s->emitting_deferred && s->late_clock && s->late_clock <= defs_count && job_count+1 < MAX_JOBS);
    active = ++job_count;
    Observation* j = jobs + active;
    const WfDeferredInline* d = (const WfDeferredInline*)s->inl_defs + s->late_clock - 1;
    j->id = s->late_clock;
    check_tokens(s,j->id);
    record_inputs(s,active);
    j->start = op_count + s->mop_count;
    j->name = d->name_id;
    j->align = wf_fn_align_of_cold(s, j->name);
    assert(j->start == jobs[active-1].end);
    j->tok_count = d->tok_count;
    j->params_lazy = !!(d->inl_flags & BUSTER_WF_INL_PARAMS_LAZY);
    lazy += j->params_lazy;
}

static void end_function(const WfEngine* s)
{
    assert(active && s->fn_fixup_count && s->late_clock == jobs[active].id);
    Observation* j = jobs + active;
    j->fn = s->fn_fixups[s->fn_fixup_count-1];
    j->end = op_count + s->mop_count;
    j->obj = wf_obj_mark(s);
    const WfObjMark* last = &jobs[active-1].obj;
    assert(s->sym_count <= BUSTER_WF_MAX_SYMS && s->sym_count >= last->sym_count);
    memcpy(requests+last->sym_count, s->syms+last->sym_count, (s->sym_count-last->sym_count)*sizeof(*requests));
    j->definition = s->syms[j->fn.sym_idx];
    j->defined = j->fn.sym_idx;
    j->labels = s->label_count;
    j->callee = s->fn_used_callee;
    j->frame = ((uint32_t)(-s->fn_next_slot) + 15u) & ~15u;
    j->realign = s->realign_fn_count - last->realign_fn_count;
    assert(j->realign <= 1);
    const uint32_t sub = j->start + 3u + j->callee;
    if (sub < op_count && !j->realign && j->frame > 256u + 8u*(j->callee & 1u) + 8u*j->callee)
        j->frame_fix = j->frame - 8u*j->callee;
    j->counts = counts(s);
    j->events = events;
    save_data(s,active);
    if (!s->redeclared_count) observe_tables(s,active);
    active = 0;
}

static bool raw_label(uint64_t op)
{
    return (((uint32_t)op >> 20) & BUSTER_WF_MOP_FLAG_LABEL) && (op >> 32) >= BUSTER_WF_RAW_RELOC_LBL_BASE;
}

static void capture_ops(const WfEngine* s)
{
    assert(s->mop_count <= MAX_MOPS-op_count);
    if (s->mop_count) events.flushes++;
    serial_waste += (0u - s->mop_count)&15u;
    for (uint32_t i = 0; i < s->mop_count; ++i)
    {
        uint64_t m = s->mops[i];
        if (raw_label(m))
        {
            uint32_t r = (uint32_t)(m >> 32) - BUSTER_WF_RAW_RELOC_LBL_BASE;
            assert(r < s->raw_reloc_count);
            raw[op_count] = s->raw_relocs[r];
        }
        ops[op_count++] = m;
    }
}

#include "encode.h"
#ifdef ISOLATED_LOWERING
#include "isolate.h"
#endif
#ifdef WATCH_ACCESSES
#include "access.h"
#endif

#ifdef BUSTER_WF_INL_IN_TILE
static uint32_t ht_finds, single_calls;
static void report_walker(const WfEngine* s)
{
    const char* path = getenv("REPLAY_WALK");
    if (!path) return;
    FILE* f = fopen(path,"w");
    assert(f && single_calls == job_count);
    uint32_t cap = 128;
    while (cap < 2*defs_count) cap *= 2;
    fprintf(f,"defs=%u single_calls=%u lookups=%u c99=%u keep=%u alias=%u ascending=%u in_tile=%u packed=%u hash_if_used=%u both_maps_if_used=%u\n",
            defs_count,single_calls,ht_finds,s->inl_has_c99,s->keep_fn_count,s->sym_alias_count,!descending,
            in_tile_bodies,packed_bodies,2*cap,16*((defs_count+63)/64));
    assert(!fclose(f));
}
#endif

static void end_walk(const WfEngine* s)
{
    collecting = false;
    if (!events.check)
    {
        kept = job_count;
        retained_flushes = events.flushes;
        retained_waste = serial_waste;
    }
    assert(!depth && !dead_active && events.suspends == events.resume && op_count == jobs[job_count].end && !active);
    const Counts a = jobs[0].counts;
    const Counts b = counts(s);
    const WfObjMark* z = &jobs[0].obj;
    printf("end jobs=%u lazy=%u mops=%u last=%u labels=%u fixups=%u text=%u syms=%u rels=%u\n",
           job_count, lazy, op_count, jobs[job_count].end, s->label_count, s->fn_fixup_count, s->text_used, s->sym_count, s->reloc_count);
    printf("events suspend=%u struct_entry=%u proto_entry=%u array_entry=%u member_put=%u extra_set=%u names_at=%u names_back=%u finish=%u align=%u check=%u\n",
           events.suspends, events.structs, events.protos, events.arrays, events.members, events.extra, events.names_at,
           events.names_back, events.finish, events.align, events.check);
    printf("delta structs=%u fields=%u sigs=%u array=%u identifiers=%u string_pool=%u i64=%u f64=%u\n",
           b.structures-a.structures,b.fields-a.fields,b.signatures-a.signatures,b.arrays-a.arrays,
           b.identifiers-a.identifiers,b.strings-a.strings,b.words-a.words,b.floats-a.floats);
    printf("delta syms=%u text=%u rodata=%u data=%u bss=%u drel=%u tdata=%u tbss=%u tls_reloc=%u realign=%u\n",
           s->sym_count-z->sym_count,s->text_used-z->text_used,s->rodata_used-z->rodata_used,s->data_used-z->data_used,
           s->bss_used-z->bss_used,s->data_reloc_count-z->data_reloc_count,s->tdata_used-z->tdata_used,s->tbss_used-z->tbss_used,
           s->tls_reloc_count-z->tls_reloc_count,s->realign_fn_count-z->realign_fn_count);
    printf("elf counts section_objects=%u init=%u aliases=%u outside=%u weak_attribute=%u weak_pragma=%u null=%u raw=%u realign=%u\n",
           s->sec_obj_count,s->init_fn_count,s->sym_alias_count,s->outside_fns,s->attr_weak_count,s->pragma_weak_count,
           s->null_tests,s->raw_reloc_count,s->realign_fn_count);
    printf("retained=%u checks=%u flushes=%u dead=%u discarded_mops=%u label_data=%u sig_ext=%u vec=%u preamble_dirty=%u ids=%u\n",
           kept,job_count-kept,events.flushes,events.dead,events.discarded,events.label_data,b.ext-a.ext,
           b.vectors-a.vectors,s->pre_inl_emitted_dirty,b.identifiers);
    printf("suspensions struct=%u proto=%u always_inline=%u other=%u binds=%u tags=%u slices_struct=%u slices_proto=%u slices_inline=%u slices_other=%u local_swap=%u set_proto=%u\n",
           events.suspended[1],events.suspended[2],events.suspended[3],events.suspended[0],events.binds,events.tags,
           events.slices[1],events.slices[2],events.slices[3],events.slices[0],events.swaps,events.set_proto);
    fflush(stdout);
#ifdef ISOLATED_LOWERING
    verify_independent(s);
#endif
#ifdef BUSTER_WF_INL_IN_TILE
    report_walker(s);
#endif
    experiment(s);
#ifdef WATCH_ACCESSES
    summarize_accesses();
#endif
}

// Keep the hooks read-only with respect to the observed compiler.
#ifdef DIAGNOSTIC_TRIAL
static bool trace_rejection, checking_tail;
#endif
PASSIVE void __cyg_profile_func_enter(void* fn, void* site)
{
    (void)site;
#ifdef DIAGNOSTIC_TRIAL
    if (trace_rejection)
    {
        if (observing && fn == (void*)wf_name_dead_fns_cold) checking_tail = true;
        if (observing && fn == (void*)wf_lower_function && serial.emitting_deferred)
            printf("required\t%u\t%u\n",serial.late_clock,checking_tail);
        return;
    }
#endif
#ifdef ISOLATED_LOWERING
    if (lowering_private) private_entry(fn);
#endif
    if (observing && !in_hook)
    {
        in_hook = true;
        if (fn == (void*)wf_emit_referenced_inlines_cold) begin_walk(&serial);
        else if (collecting)
        {
#ifdef BUSTER_WF_INL_IN_TILE
            if (fn == (void*)wf_inl_ht_find) ht_finds++;
            if (fn == (void*)wf_emit_one_deferred_inline_cold) single_calls++;
#endif
#ifdef WATCH_ACCESSES
            if (fn == (void*)wf_emit_one_deferred_inline_cold) start_watching(&serial);
#endif
            if (fn == (void*)wf_lower_function) begin_function(&serial);
            else if (fn == (void*)wf_encode_flush) capture_ops(&serial);
            else if (fn == (void*)wf_label_data_resolve_cold) events.label_data += serial.label_data_fixup_count;
            else if (fn == (void*)wf_dead_begin_cold && !serial.dead)
            {
                dead_start = op_count + serial.mop_count;
                assert(!dead_active);
                dead_active = true;
                events.dead++;
            }
            else if (fn == (void*)wf_undo_suspend_scopes)
            {
                events.suspends++;
                events.suspended[mat[depth]]++;
                events.binds += serial.undo_count;
                events.tags += serial.tag_undo_count;
            }
            else if (fn == (void*)wf_undo_resume_scopes) events.resume++;
            else if (fn == (void*)wf_swap_local_ex) events.swaps++;
            else if (fn == (void*)wf_set_fn_proto_idx) events.set_proto++;
            else if (fn == (void*)wf_lazy_prepare_tile_slice_cold) events.slices[mat[depth]]++;
            else if (fn == (void*)wf_ai_fn)
            {
                assert(depth < 255);
                mat[++depth] = 3;
            }
            else if (fn == (void*)wf_materialize_struct_cold || fn == (void*)wf_materialize_fn_proto_cold)
            {
                bool st = fn == (void*)wf_materialize_struct_cold;
                if (st) events.structs++;
                else events.protos++;
                assert(depth < 255);
                mat[++depth] = st ? 1 : 2;
            }
            else if (fn == (void*)wf_make_array_type_cold) events.arrays++;
            else if (fn == (void*)wf_member_l1_put) events.members++;
            else if (fn == (void*)wf_set_ty_extra_full) events.extra++;
            else if (fn == (void*)wf_names_at_cold) events.names_at++;
            else if (fn == (void*)wf_names_back_cold) events.names_back++;
            else if (fn == (void*)wf_finish_func_sym_cold) events.finish++;
            else if (fn == (void*)wf_realign_frame_cold) events.align++;
            else if (fn == (void*)wf_name_dead_fns_cold)
            {
                if (!events.check++)
                {
                    kept = job_count;
                    retained_flushes = events.flushes;
                    retained_waste = serial_waste;
                }
            }
        }
        in_hook = false;
    }
}

PASSIVE void __cyg_profile_func_exit(void* fn, void* site)
{
    (void)site;
    if (observing && collecting && !in_hook)
    {
        in_hook = true;
#ifdef ISOLATED_LOWERING
        if (fn == (void*)wf_emit_one_deferred_inline_cold) actual_raw[job_count] = serial.raw_reloc_count;
#endif
#ifdef WATCH_ACCESSES
        if (fn == (void*)wf_emit_one_deferred_inline_cold) stop_watching(&serial);
#endif
        if (fn == (void*)wf_lower_function) end_function(&serial);
        else if (fn == (void*)wf_names_back_cold)
        {
            assert(serial.redeclared_count && !active && job_count);
            observe_tables(&serial,job_count);
        }
        else if (fn == (void*)wf_dead_end_cold && dead_active && !serial.dead)
        {
            if (op_count > dead_start)
            {
                events.discarded += op_count-dead_start;
                op_count = dead_start;
            }
            dead_active = false;
        }
        else if (fn == (void*)wf_ai_fn)
        {
            assert(depth && mat[depth] == 3);
            depth--;
        }
        else if (fn == (void*)wf_materialize_struct_cold || fn == (void*)wf_materialize_fn_proto_cold)
        {
            assert(depth && mat[depth] == (fn == (void*)wf_materialize_struct_cold ? 1u : 2u));
            depth--;
        }
        if (fn == (void*)wf_emit_referenced_inlines_cold)
        {
            end_walk(&serial);
            callbacks++;
        }
        in_hook = false;
    }
}

int main(int argc, char** argv)
{
    cli.tool = "observer";
    uint32_t target = 0;
    for (int i = 1; i < argc; i++)
    {
        if (!strcmp(argv[i],"--tile-target") && i+1 < argc) target = (uint32_t)strtoul(argv[++i],NULL,10);
        else wf_cli_take(&cli, argc, argv, &i);
    }
    assert(wf_cli_check(&cli) && cli.in_count == 1 && cli.out_path);
    assert(wf_engine_init_ex(&serial, BUSTER_WF_SLAB_BYTES, BUSTER_WF_INIT_UNITY));
    wf_cli_apply(&cli, &serial);
    if (target) serial.tile_target = target;
    serial.batch_rem_plus1 = 1;
#ifdef DIAGNOSTIC_TRIAL
    trace_rejection = getenv("ERROR_REFERENCE") != NULL;
#endif
    observing = true;
    bool ok = wf_compile_unit_pooled(&serial, cli.in_files[0], false);
    observing = false;
#ifdef DIAGNOSTIC_TRIAL
    assert(trace_rejection && !ok && serial.fail_reason);
    wf_cli_report_failure(&serial,cli.in_files[0],serial.fail_reason,NULL);
    return 1;
#endif
    if (!ok) fprintf(stderr, "observation failed: %s\n", serial.fail_reason);
    assert(ok && callbacks == 1 && !collecting && !active);
    verify_driver(&serial);
    free_history();
    free(uses);
    free(references);
    assert(wf_write_elf_file(&serial, cli.out_path));
    wf_engine_destroy(&serial);
    return 0;
}
#ifdef WATCH_ACCESSES
#pragma clang attribute pop
#endif
