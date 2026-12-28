// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Serial Linux snapshot experiment. Only one invocation is active at a time.
// The parent consumes a private pipe, reaps the child, then proceeds. No
// shared writable compiler mappings, no output files or clocks in the child.
#include <errno.h>
#include <sys/wait.h>

typedef struct
{
    WfObjMark from, to;
    WfObjSym fn;
    uint32_t function, dead, align, realigned;
    uint32_t structs, fields, sigs, arrays, extensions;
    uint32_t changed_protos, lazy_structs, failed;
    uint32_t reset, raw_peak, raw_tail, raw_base, labels, patches, fixups, label_data;
    uint32_t aligned_literal, uses_section_alignment, requests;
    uint32_t string_begin, string_bytes;
#ifdef DIAGNOSTIC_TRIAL
    bool named;
    char reason[sizeof(((WfEngine*)0)->fail_text)];
#endif
} Summary;

static Summary* lowering_private;
// Which original rows remain lazy at the current snapshot.
static bool* pending_struct;
static uint16_t* pending_proto;

PASSIVE static void private_entry(void* fn)
{
    Summary* h = lowering_private;
    if (fn == (void*)wf_emit_ldouble_literal_cold || fn == (void*)wf_str_lit_char_width ||
        fn == (void*)wf_emit_wide_str_cold)
        h->aligned_literal = 1;
    if (fn == (void*)wf_init_lit_shift) h->uses_section_alignment = 1;
    if (fn == (void*)wf_obj_offset) ++h->requests;
    if (fn == (void*)wf_flush_and_patch_tile)
    {
        assert(!serial.fn_fixup_count);
        h->reset = 1;
    }
    if (fn == (void*)wf_emit_raw_reloc_cold)
    {
        uint32_t high = serial.raw_reloc_count+1u;
        if (high > h->raw_peak) h->raw_peak = high;
    }
}

typedef struct
{
    Summary h;
    uint8_t* text;
    uint8_t* data;
    uint8_t* ro;
    WfObjReloc* code_relocs;
    WfObjReloc* data_relocs;
    WfObjReloc* tls_relocs;
    WfObjSym* symbols;
    uint32_t* identifiers;
    uint32_t* dead;
    uint32_t* forced;
    uint32_t* cleared;
    uint8_t* spellings;
} Capsule;

typedef struct { uint32_t data, ro, bss, tbss, raw; } Bases;

static Bases section_bases(const WfEngine* s)
{
    return (Bases){s->data_used,s->rodata_used,s->bss_used,s->tbss_used,0};
}

static void send_span(int fd, const void* src, size_t n)
{
    const uint8_t* p = src;
    while (n)
    {
        ssize_t x = write(fd,p,n);
        if (x < 0 && errno == EINTR) continue;
        assert(x > 0);
        p += x;
        n -= (size_t)x;
    }
}

static void receive_span(int fd, void* dest, size_t n)
{
    uint8_t* p = dest;
    while (n)
    {
        ssize_t x = read(fd,p,n);
        if (x < 0 && errno == EINTR) continue;
        if (x <= 0) break;
        p += x;
        n -= (size_t)x;
    }
    assert(!n);
}

static void* receive_allocated(int fd, size_t n)
{
    if (!n) return NULL;
    void* p = malloc(n);
    assert(p);
    receive_span(fd,p,n);
    return p;
}

static void free_capsule(Capsule* c)
{
    free(c->text);
    free(c->data);
    free(c->ro);
    free(c->code_relocs);
    free(c->data_relocs);
    free(c->tls_relocs);
    free(c->symbols);
    free(c->identifiers);
    free(c->dead);
    free(c->forced);
    free(c->cleared);
    free(c->spellings);
    *c = (Capsule){0};
}

static void deposit(int fd, WfEngine* e, uint32_t id, Bases bases)
{
    // This is the child. Even its scratch pointers address private memory.
    WfDeferredInline* d = (WfDeferredInline*)e->inl_defs+id-1;
    assert(!d->emitted && !e->emitting_deferred && d->name_id == defs[id].name);
    assert(bases.ro >= e->rodata_used && bases.ro <= e->rodata_cap);
    assert(bases.data >= e->data_used && bases.data <= e->data_cap);
    assert(bases.bss >= e->bss_used && bases.tbss >= e->tbss_used);
    e->data_used = bases.data;
    e->rodata_used = bases.ro;
    e->bss_used = bases.bss;
    e->tbss_used = bases.tbss;
    Summary h = {.from=wf_obj_mark(e),.align=wf_fn_align_of_cold(e,d->name_id)};
    // Model only the occupied slots. Earlier TLS entries already belong to
    // the publisher. These prefix entries will be drained and discarded.
    h.raw_base = bases.raw;
    assert(!e->raw_reloc_count && h.raw_base <= BUSTER_WF_MAX_RAW_RELOCS);
    for (unsigned k = 0; k < h.raw_base; k++)
    {
        e->label_off[BUSTER_WF_RAW_RELOC_LBL_BASE+k] = 0;
        e->raw_relocs[k] = (WfRawReloc){0};
    }
    e->raw_reloc_count = h.raw_base;
    h.from.tls_reloc_count += h.raw_base;
    // Observe the largest local placement request in isolation. If a
    // literal shift consults the old alignment the simple rule cannot apply.
    e->data_align = e->bss_align = 16;
    const Counts before = counts(e);
    const uint32_t old_dead = e->dead_name_count;
    const WfObjMark a = h.from;
    if (!e->ident_sym_idx[d->name_id]) wf_name_deferred_fn_cold(e,d->name_id);
    h.function = e->ident_sym_idx[d->name_id];
    assert(h.function && e->syms[h.function].shndx == SHN_UNDEF);
    d->emitted = true;
    if (id <= e->pre_hwm_inl) e->pre_inl_emitted_dirty = true;
    e->emitting_deferred = true;
    lowering_private = &h;
    wf_emit_one_deferred_inline_cold(e,e->tile,e->tile->kind,e->tile->data,d,id-1,
                                     e->lazy_static_fns,e->redeclared_count != 0);
    lowering_private = NULL;
    h.raw_tail = e->raw_reloc_count;
    h.labels = e->label_count;
    h.fixups = e->fn_fixup_count;
    h.label_data = e->label_data_fixup_count;
    if (!e->failed) wf_encode_flush(e);
    h.patches = e->patch_count;
    if (!e->failed) wf_flush_and_patch_tile(e);
    if (e->failed)
    {
        h.failed = 1;
#ifdef DIAGNOSTIC_TRIAL
        h.named = e->fail_reason == e->fail_text;
        size_t n = strlen(e->fail_reason);
        assert(n < sizeof(h.reason));
        memcpy(h.reason,e->fail_reason,n+1);
#endif
        send_span(fd,&h,sizeof(h));
        return; // discard speculative diagnostics
    }
    assert(!e->mop_count && !e->patch_count && !e->fn_fixup_count && !e->label_count);
    h.to = wf_obj_mark(e);
    assert(!h.uses_section_alignment);
    WfObjMark b = h.to;
    h.fn = e->syms[h.function];
    assert(h.fn.shndx == BUSTER_WF_SH_TEXT && h.fn.value >= a.text_used && h.fn.value+h.fn.size == b.text_used);
    assert(!e->sec_obj_count && !e->init_fn_count && !e->tdata_used && !e->null_tests);
    assert(b.sym_count >= a.sym_count && b.data_used >= a.data_used && b.rodata_used >= a.rodata_used);
    assert(b.reloc_count >= a.reloc_count && b.data_reloc_count >= a.data_reloc_count && b.tls_reloc_count >= a.tls_reloc_count);
    assert(e->dead_name_count >= old_dead);
    // Attribute parsing may intern a spelling (for example "hidden").
    // Only private identities that cannot escape the packet may be discarded.
    assert(e->ident_count >= before.identifiers && e->str_pool_used >= before.strings);
    for (unsigned j = before.identifiers+1; j <= e->ident_count; ++j)
        assert(!e->ident_sym_idx[j] && !e->ident_asm_off[j]);
    for (unsigned j = a.sym_count; j < b.sym_count; ++j)
    {
        unsigned off = e->syms[j].name_off;
        if (off & BUSTER_WF_IDENT_SRC_BIT) assert((off & ~BUSTER_WF_IDENT_SRC_BIT) <= before.identifiers);
    }
    for (unsigned j = old_dead; j < e->dead_name_count; ++j) assert(e->dead_names[j] <= before.identifiers);
    h.string_begin = before.strings;
    h.string_bytes = e->str_pool_used-before.strings;
    h.dead = e->dead_name_count-old_dead;
    h.realigned = b.realign_fn_count-a.realign_fn_count;
    h.structs = e->struct_count-before.structures;
    h.fields = e->struct_field_count-before.fields;
    h.arrays = e->arr_count-before.arrays;
    h.sigs = e->fn_sig_count-before.signatures;
    h.extensions = e->fn_sig_ext_used-before.ext;
    uint32_t* refs = calloc(b.sym_count-a.sym_count+1,sizeof(*refs));
    uint32_t* forced = malloc(tables[STRUCTURE].limit[0]*sizeof(*forced));
    uint32_t* cleared = malloc(tables[PROTO].limit[0]*sizeof(*cleared));
    assert(refs && forced && cleared);
    for (unsigned name = 1; name <= before.identifiers; ++name)
    {
        uint32_t idx = e->ident_sym_idx[name];
        if (h.string_bytes && e->ident_asm_off[name] && e->ident_asm_off[name] >= h.string_begin)
            assert(idx >= a.sym_count && e->syms[idx].name_off == e->ident_asm_off[name]);
        if (idx >= a.sym_count)
        {
            assert(idx < b.sym_count && !refs[idx-a.sym_count]);
            refs[idx-a.sym_count] = name;
        }
        if (e->fn_proto_idx[name] != pending_proto[name])
        {
            assert(pending_proto[name] && !e->fn_proto_idx[name]);
            cleared[h.changed_protos++] = name;
        }
    }
    for (unsigned st = 1; st < tables[STRUCTURE].limit[0]; ++st)
        if (pending_struct[st] && !e->structs[st].has_lazy) forced[h.lazy_structs++] = st;
    send_span(fd,&h,sizeof(h));
    send_span(fd,e->text+h.fn.value,h.fn.size);
    send_span(fd,e->data_sec+a.data_used,b.data_used-a.data_used);
    send_span(fd,e->rodata+a.rodata_used,b.rodata_used-a.rodata_used);
    send_span(fd,e->relocs+a.reloc_count,(b.reloc_count-a.reloc_count)*sizeof(WfObjReloc));
    send_span(fd,e->data_relocs+a.data_reloc_count,(b.data_reloc_count-a.data_reloc_count)*sizeof(WfObjReloc));
    if (b.tls_reloc_count > a.tls_reloc_count)
        send_span(fd,e->tls_relocs+a.tls_reloc_count,(b.tls_reloc_count-a.tls_reloc_count)*sizeof(WfObjReloc));
    send_span(fd,e->syms+a.sym_count,(b.sym_count-a.sym_count)*sizeof(WfObjSym));
    send_span(fd,refs,(b.sym_count-a.sym_count)*sizeof(*refs));
    if (h.dead) send_span(fd,e->dead_names+old_dead,h.dead*sizeof(uint32_t));
    send_span(fd,forced,h.lazy_structs*sizeof(uint32_t));
    send_span(fd,cleared,h.changed_protos*sizeof(uint32_t));
    if (h.string_bytes) send_span(fd,e->str_pool+h.string_begin,h.string_bytes);
    free(refs);
    free(forced);
    free(cleared);
}

static void retrieve(int fd, Capsule* c)
{
    receive_span(fd,&c->h,sizeof(c->h));
    if (c->h.failed) return;
    WfObjMark a = c->h.from, b = c->h.to;
    c->text = receive_allocated(fd,c->h.fn.size);
    c->data = receive_allocated(fd,b.data_used-a.data_used);
    c->ro = receive_allocated(fd,b.rodata_used-a.rodata_used);
    c->code_relocs = receive_allocated(fd,(b.reloc_count-a.reloc_count)*sizeof(WfObjReloc));
    c->data_relocs = receive_allocated(fd,(b.data_reloc_count-a.data_reloc_count)*sizeof(WfObjReloc));
    c->tls_relocs = receive_allocated(fd,(b.tls_reloc_count-a.tls_reloc_count)*sizeof(WfObjReloc));
    c->symbols = receive_allocated(fd,(b.sym_count-a.sym_count)*sizeof(WfObjSym));
    c->identifiers = receive_allocated(fd,(b.sym_count-a.sym_count)*sizeof(uint32_t));
    c->dead = receive_allocated(fd,c->h.dead*sizeof(uint32_t));
    c->forced = receive_allocated(fd,c->h.lazy_structs*sizeof(uint32_t));
    c->cleared = receive_allocated(fd,c->h.changed_protos*sizeof(uint32_t));
    c->spellings = receive_allocated(fd,c->h.string_bytes);
}

static void lower_private(uint32_t id, Capsule* c, Bases bases)
{
    assert(in_hook && !serial.elf_map && !serial.elf_direct_data && !serial.pipe_active);
    int fds[2];
    assert(pipe(fds) == 0);
    pid_t pid = fork();
    assert(pid >= 0);
    if (!pid)
    {
        assert(close(fds[0]) == 0);
        deposit(fds[1],&serial,id,bases);
        assert(close(fds[1]) == 0);
        _exit(0);
    }
    assert(close(fds[1]) == 0);
    retrieve(fds[0],c);
    assert(close(fds[0]) == 0);
    pid_t result;
    int status;
    do result = waitpid(pid,&status,0); while (result == -1 && errno == EINTR);
    assert(result == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0);
#ifdef DIAGNOSTIC_TRIAL
    if (c->h.failed) printf("attempt\t%u\t%s\n",id,c->h.reason);
#endif
}
