// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Separate, deliberately expensive test of isolated *C lowering*. Run before
// the serial emitter, with no schedule or state from a previous compilation.
#ifndef BUSTER_WF_INL_IN_TILE
#error This experiment uses the single-definition emitter at 560d650c9
#endif
#ifdef WATCH_ACCESSES
#error Keep access sampling separate
#endif
#include "collect.h"
#include "align.h"
#include "merge.h"

static Capsule private_job[MAX_JOBS];
static uint32_t guessed[MAX_JOBS], independently_seen[MAX_JOBS];
static bool predicted[MAX_JOBS], issued[MAX_JOBS], committed[MAX_JOBS], dead_request[MAX_JOBS];
static uint32_t npredicted, independent_count, accepted_count, replay_count, replay_tokens;
static uint32_t placement_changes, warnings_suppressed, missed, eager_failures;
static uint32_t private_structs, private_fields, private_protos, private_sigs, private_arrays;
static uint32_t private_ext, private_lazy;
static const char* independent_order;
static FILE* log_private;
static uint32_t carry_raw, carry_patches, carry_labels, carry_fixups, carry_data;
static uint32_t predicted_raw[MAX_JOBS], actual_raw[MAX_JOBS], raw_retries;
static bool omit_raw, conservative;
#include "refresh.h"
#ifdef BOUNDED_TRIAL
#include "pending.h"
#endif

static void predict(uint32_t id)
{
    if (defs[id].candidate && !predicted[id])
    {
        predicted[id] = true;
        guessed[npredicted++] = id;
    }
}

#ifdef DIRECT_NAMES
#include "direct.h"
#endif

static void root_hint_scan(void)
{
    for (unsigned id = 1; id <= defs_count; ++id)
        if (defs[id].root) predict(id);
#ifdef DIRECT_NAMES
    closure_from_spans(&serial);
#else
    for (unsigned k = 0; k < npredicted; ++k)
    {
        Definition d = defs[guessed[k]];
        for (unsigned j = d.begin; j < d.end; ++j)
            for (unsigned id = by_name[uses[j]&USE_MASK]; id; id = defs[id].next)
                predict(id);
    }
#endif
    independent_order = getenv("ISOLATE_ORDER");
#ifdef BOUNDED_TRIAL
    assert(!independent_order);
    independent_order = "bounded";
    return;
#endif
    if (!independent_order) independent_order = "shuffle1";
    if (!strcmp(independent_order,"reverse"))
    {
        for (unsigned a = 0; a < npredicted/2; ++a)
        {
            unsigned b = npredicted-1-a, temp = guessed[a];
            guessed[a] = guessed[b];
            guessed[b] = temp;
        }
    }
    else if (!strncmp(independent_order,"shuffle",7))
    {
        uint32_t seed = (uint32_t)strtoul(independent_order+7,NULL,10);
        assert(seed);
        for (unsigned i = npredicted; i > 1; --i)
        {
            seed = seed*1664525u+1013904223u;
            unsigned j = seed%i, temp = guessed[j];
            guessed[j] = guessed[i-1];
            guessed[i-1] = temp;
        }
    }
    else assert(!strcmp(independent_order,"discovery") || !strcmp(independent_order,"cursor"));
}

static void check_request(uint32_t name)
{
    for (unsigned id = by_name[name]; id; id = defs[id].next)
        if (defs[id].candidate && !committed[id]) dead_request[id] = true;
}

static void seed_writer(const WfEngine* s)
{
    prepare_output(s);
    for (unsigned j = 0; j < s->sym_alias_count; ++j)
    {
        unsigned name = s->sym_aliases[j].target_id;
        if (name && !writer.ident_sym_idx[name] && wf_inl_has_def(s,name))
            wf_name_deferred_fn_cold(&writer,name);
    }
    bool all = s->keep_fn_count > 32;
    for (unsigned j = 0; j < (all ? defs_count : s->keep_fn_count); ++j)
    {
        unsigned name = all ? defs[j+1].name : s->keep_fn_ids[j];
        if (!writer.ident_sym_idx[name] && (all || wf_inl_has_def(s,name)))
            wf_name_deferred_fn_cold(&writer,name);
    }
    for (unsigned j = 0; j < s->dead_name_count; ++j) check_request(s->dead_names[j]);
}

static uint32_t displacement(const Capsule* c)
{
    WfObjMark a = c->h.from, b = c->h.to;
    // Keep section lengths out of the snapshot. Rerun at the actual base
    // when an aligned append might have different leading padding.
    unsigned mask = 0;
    if (a.rodata_used != b.rodata_used && ((a.rodata_used^writer.rodata_used)&15u) &&
        (conservative || c->h.aligned_literal)) mask |= 1;
    if (a.data_used != b.data_used && a.data_used != writer.data_used && (conservative || !movable(c,true))) mask |= 2;
    if (a.bss_used != b.bss_used && a.bss_used != writer.bss_used && (conservative || !movable(c,false))) mask |= 4;
    if (a.tbss_used != b.tbss_used && a.tbss_used != writer.tbss_used) mask |= 8;
    return mask;
}

static void admit(uint32_t id, bool checks, Walker* w)
{
    assert(!committed[id] && defs[id].candidate);
#ifdef BOUNDED_TRIAL
    before_admit(id,checks,w);
#endif
    if (!checks && window && accepted_count && accepted_count%window == 0) resolve_selected(&serial);
    committed[id] = true;
    independently_seen[++independent_count] = id;
#ifdef DIAGNOSTIC_TRIAL
    printf("required\t%u\t%u\n",id,checks);
#endif
    Capsule* c = private_job+id;
    if (!issued[id])
    {
        missed += !predicted[id];
        lower_private(id,c,section_bases(&writer));
#ifdef BOUNDED_TRIAL
        active_bytes(c);
#endif
        issued[id] = true;
    }
#ifdef DIAGNOSTIC_TRIAL
    if (c->h.failed)
    {
        // The entire output is still private. Confirm the failure on demand.
        Capsule replay = {0};
        lower_private(id,&replay,section_bases(&writer));
        assert(replay.h.failed && c->h.named == replay.h.named && !strcmp(replay.h.reason,c->h.reason));
        assert(!job_count && !op_count && !first_elf);
        printf("stop\t%u\t%u\t%u\t%u\n",id,checks,accepted_count,replay.h.named);
        observing = false;
        memcpy(serial.fail_text,replay.h.reason,sizeof(serial.fail_text));
        assert(!serial.failed && serial.in_file == cli.in_files[0]);
        wf_fail_cold(&serial,replay.h.named ? serial.fail_text : replay.h.reason);
        wf_cli_report_failure(&serial,cli.in_files[0],serial.fail_reason,NULL);
        assert(!fflush(NULL));
        _exit(1);
    }
#else
    if (c->h.failed) fprintf(stderr,"required body failed id=%u\n",id);
#endif
    assert(!c->h.failed);
    uint32_t mask = checks ? 0 : displacement(c);
    if (!checks)
    {
        if (c->h.reset || carry_labels+BUSTER_WF_FN_LABEL_ROOM >= BUSTER_WF_MAX_LABELS ||
            carry_fixups >= BUSTER_WF_MAX_FN_FIXUPS || carry_data)
            carry_raw = carry_patches = carry_labels = carry_fixups = carry_data = 0;
        // All branches, including buffered ones, must fit on this corpus.
        // A marginal patch count would require modeling the mop-ring prefix.
        assert(carry_patches+512 < BUSTER_WF_MAX_PATCHES);
        if (carry_raw && carry_raw+c->h.raw_peak > BUSTER_WF_MAX_RAW_RELOCS)
        {
            ++raw_retries;
            if (!omit_raw) mask |= 16;
        }
    }
    if (mask)
    {
        ++replay_count;
        replay_tokens += defs[id].tokens;
        Capsule x = {0};
        Bases retry = section_bases(&writer);
        if (mask & 16u) retry.raw = carry_raw;
        lower_private(id,&x,retry);
#ifdef BOUNDED_TRIAL
        active_bytes(&x);
#endif
        assert(!x.h.failed && !displacement(&x));
        if (!(mask & 16u))
        {
            assert(x.h.fn.size == c->h.fn.size);
            compare_span("layout-dependent text",0,x.text,c->text,x.h.fn.size);
        }
        else printf("isolated raw id=%u incoming=%u entries=%u text_before=%u text_after=%u\n",id,carry_raw,
                    x.h.to.tls_reloc_count-x.h.from.tls_reloc_count,c->h.fn.size,x.h.fn.size);
        placement_changes += x.h.to.data_used-x.h.from.data_used != c->h.to.data_used-c->h.from.data_used ||
                             x.h.to.bss_used-x.h.from.bss_used != c->h.to.bss_used-c->h.from.bss_used ||
                             x.h.to.rodata_used-x.h.from.rodata_used != c->h.to.rodata_used-c->h.from.rodata_used;
        free_capsule(c);
        *c = x;
    }
    if (!checks)
    {
        slide_section(c,true,writer.data_used);
        slide_section(c,false,writer.bss_used);
    }
    Summary h = c->h;
    unsigned before_syms = writer.sym_count;
    if (!checks)
    {
        assert(!defs[id].c99);
        ++accepted_count;
        requested(c);
        integrate(&writer,id,c);
        carry_labels += h.labels;
        carry_patches += h.patches;
        carry_fixups += h.fixups;
        carry_data = h.label_data;
        if (mask & 16u) carry_raw = h.raw_tail;
        else
        {
            carry_raw += h.raw_tail;
            if (carry_raw > BUSTER_WF_MAX_RAW_RELOCS) carry_raw -= BUSTER_WF_MAX_RAW_RELOCS;
        }
        predicted_raw[accepted_count] = carry_raw;
        private_structs += h.structs;
        private_fields += h.fields;
        private_arrays += h.arrays;
        private_sigs += h.sigs;
        private_ext += h.extensions;
        private_protos += h.changed_protos;
        private_lazy += h.lazy_structs;
    }
    for (unsigned j = 0; j < h.dead; ++j) check_request(c->dead[j]);
    for (unsigned j = 0; j < h.to.sym_count-h.from.sym_count; ++j)
    {
        if (c->symbols[j].shndx != SHN_UNDEF) continue;
        unsigned name = c->identifiers[j];
        for (unsigned dest = by_name[name]; dest; dest = defs[dest].next)
            if (defs[dest].candidate && !committed[dest]) offer(w,dest);
    }
    if (log_private)
        fprintf(log_private,"%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n",
                independent_count,id,checks,w->pass,mask,h.fn.size,h.lazy_structs,h.changed_protos,h.structs,h.fields,
                h.sigs,h.extensions,h.arrays,h.to.sym_count-h.from.sym_count,writer.sym_count-before_syms,
                h.to.rodata_used-h.from.rodata_used,h.to.data_used-h.from.data_used,h.to.bss_used-h.from.bss_used);
    free_capsule(c);
#ifdef BOUNDED_TRIAL
    q.cursor_len = 0;
#endif
}

static void run_private_walk(const WfEngine* s)
{
    assert(!s->elf_map && !s->elf_direct_data && !s->inl_has_c99 && !s->pipe_active);
    assert(!job_count && !op_count && !active && in_hook);
    seed_writer(s);
    omit_raw = getenv("ISOLATE_BARE") != NULL;
    conservative = getenv("ISOLATE_CONSERVATIVE") != NULL;
    root_hint_scan();
    begin_preparation(&serial);
    printf("isolated begin order=%s roots=%u guesses=%u\n",independent_order,roots,npredicted);
    fflush(stdout);
    const char* path = getenv("ISOLATE_JOBS");
    if (path)
    {
        log_private = fopen(path,"w");
        assert(log_private);
        fputs("ordinal\tid\tcheck\tpass\tlayout_mask\ttext\tlazy_structs\tprotos\tstructs\tfields\tsigs\text\tarrays\trequests\taccepted\tro\tdata\tbss\n",log_private);
    }
#ifdef BOUNDED_TRIAL
    start_pending();
#else
    if (strcmp(independent_order,"cursor"))
        for (unsigned i = 0; i < npredicted; ++i)
        {
            unsigned id = guessed[i];
            assert(!issued[id]);
            lower_private(id,private_job+id,section_bases(s));
            issued[id] = true;
            eager_failures += private_job[id].h.failed;
        }
#endif
    Walker w = {.pass=1,.cursor=descending ? defs_count : 1};
    for (unsigned id = 1; id <= defs_count; id++)
        if (defs[id].root) offer(&w,id);
    for (uint32_t id; (id=advance(&w)) != 0;) admit(id,false,&w);
    uint32_t passes = w.pass;
    for (;;)
    {
        w = (Walker){.pass=1,.cursor=descending ? defs_count : 1};
        for (unsigned id = 1; id <= defs_count; id++)
            if (!committed[id] && dead_request[id]) offer(&w,id);
        uint32_t id = advance(&w);
        if (!id) break;
        do admit(id,true,&w); while ((id=advance(&w)) != 0);
    }
    uint32_t thrown = 0;
    for (unsigned id = 1; id <= defs_count; ++id)
        if (!committed[id] && issued[id])
        {
#ifdef BOUNDED_TRIAL
            detach(id);
            q.unused_tokens += defs[id].tokens;
#endif
            warnings_suppressed += private_job[id].h.failed;
            ++thrown;
            free_capsule(private_job+id);
        }
    if (log_private) assert(!fclose(log_private));
#ifdef BOUNDED_TRIAL
    finish_pending(thrown);
#endif
    finish_preparation(s);
    assert(!job_count && !op_count && !s->emitting_deferred);
    printf("isolated retained=%u passes=%u checks=%u discarded=%u missed=%u failures=%u suppressed=%u\n",
           accepted_count,passes,independent_count-accepted_count,thrown,missed,eager_failures,warnings_suppressed);
    printf("isolated layout_retries=%u tokens=%u lengths_changed=%u accepted_names=%u duplicate_names=%u owned_symbols=%u references=%u remapped=%u\n",
           replay_count,replay_tokens,placement_changes,accepted_names,rejected_names,owned_symbols,nrequests,remapped);
    printf("isolated structs=%u fields=%u sigs=%u arrays=%u ext=%u protos=%u lazy=%u\n",
           private_structs,private_fields,private_sigs,private_arrays,private_ext,private_protos,private_lazy);
    printf("isolated rebased_data=%u rebased_bss=%u raw_crossings=%u\n",shifted_data,shifted_bss,raw_retries);
    fflush(stdout);
}

#include "seal.h"

static void verify_independent(const WfEngine* s)
{
    assert(accepted_count == kept && job_count == independent_count);
    for (unsigned i = 1; i <= independent_count; i++)
    {
        if (independently_seen[i] != serial_id[i])
            fprintf(stderr,"independent order differs at %u: expected %u observed %u\n",i,serial_id[i],independently_seen[i]);
        assert(independently_seen[i] == serial_id[i]);
        if (i <= kept && actual_raw[i] != predicted_raw[i])
        {
            fprintf(stderr,"raw mismatch ordinal=%u actual=%u predicted=%u\n",i,actual_raw[i],predicted_raw[i]);
            exit(4);
        }
    }
    printf("isolated order_equal=1 prefix_syms=%u symbols=%u/%u locals=%u/%u text=%u/%u ro=%u/%u data=%u/%u bss=%u/%u\n",
           jobs[0].obj.sym_count,writer.sym_count,s->sym_count,writer.local_sym_count,s->local_sym_count,
           writer.text_used,s->text_used,writer.rodata_used,s->rodata_used,writer.data_used,s->data_used,writer.bss_used,s->bss_used);
    fflush(stdout);
    unsigned mismatches = 0;
    for (unsigned i = 1; i <= accepted_count; i++)
    {
        unsigned id = independently_seen[i];
        unsigned name = defs[id].name;
        WfObjSym a = s->syms[s->ident_sym_idx[name]];
        WfObjSym b = writer.syms[writer.ident_sym_idx[name]];
        if (a.size != b.size || memcmp(s->text+a.value,writer.text+b.value,a.size))
        {
            ++mismatches;
            fprintf(stderr,"lowering_diff ordinal=%u id=%u fn=%.*s serial=%u isolated=%u\n",i,id,
                    (int)s->ident_str_len[name],wf_ident_ptr(s,name),a.size,b.size);
        }
    }
    if (mismatches)
    {
        const char* path = getenv("ISOLATE_DIAG");
        if (path)
        {
            FILE* f = fopen(path,"wb");
            assert(f && fwrite(first_elf,1,first_size,f) == first_size && !fclose(f));
        }
        fprintf(stderr,"independent text mismatches=%u\n",mismatches);
        exit(3);
    }
    check_layout(s);
    printf("replay order=isolated retained=%u pre_elf_equal=1 elf_bytes=%u\n",kept,first_size);
}
