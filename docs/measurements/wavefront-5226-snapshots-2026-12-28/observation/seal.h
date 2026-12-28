// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Complete and seal the independent ELF before the reference compiler is
// allowed to enter the deferred walk. The file-scope checkpoint also keeps
// any experimental declaration preparation out of the reference engine.
typedef struct
{
    WfObjMark obj;
    uint32_t live, total;
} Trial;

static void send_trial(int fd, WfEngine* w)
{
    Trial t = {wf_obj_mark(w),accepted_count,independent_count};
    send_span(fd,&t,sizeof(t));
    send_span(fd,independently_seen,(t.total+1)*sizeof(uint32_t));
    send_span(fd,predicted_raw,(t.live+1)*sizeof(uint32_t));
    send_span(fd,w->ident_sym_idx,(w->ident_count+1)*sizeof(uint32_t));
    send_span(fd,w->text,w->text_used);
    send_span(fd,w->data_sec,w->data_used);
    send_span(fd,w->rodata,w->rodata_used);
    send_span(fd,w->syms,w->sym_count*sizeof(WfObjSym));
    send_span(fd,w->relocs,w->reloc_count*sizeof(WfObjReloc));
    send_span(fd,w->tls_relocs,w->tls_reloc_count*sizeof(WfObjReloc));
    send_span(fd,w->data_relocs,w->data_reloc_count*sizeof(WfObjReloc));
    assert(wf_build_elf(w) && w->elf_out_size && w->elf_out_size < UINT32_MAX);
    uint32_t n = (uint32_t)w->elf_out_size;
    send_span(fd,&n,sizeof(n));
    send_span(fd,w->elf_out,n);
}

static void receive_trial(int fd, const WfEngine* s)
{
    Trial t;
    receive_span(fd,&t,sizeof(t));
    WfEngine* w = &writer;
    WfObjMark o = t.obj;
    assert(t.live <= t.total && t.total < MAX_JOBS);
    accepted_count = t.live;
    independent_count = t.total;
    receive_span(fd,independently_seen,(t.total+1)*sizeof(uint32_t));
    receive_span(fd,predicted_raw,(t.live+1)*sizeof(uint32_t));
    while (w->ident_cap <= s->ident_count) assert(wf_grow_ident_tables_cold(w));
    receive_span(fd,w->ident_sym_idx,(s->ident_count+1)*sizeof(uint32_t));
    while (w->reloc_cap < o.reloc_count) assert(wf_grow_relocs_cold(w));
    if (w->tls_reloc_cap < o.tls_reloc_count)
    {
        w->tls_relocs = wf_slab_alloc(&w->slab,(uint64_t)o.tls_reloc_count*sizeof(WfObjReloc),64);
        w->tls_reloc_cap = o.tls_reloc_count;
        assert(w->tls_relocs);
    }
    assert(o.sym_count <= w->sym_cap && o.text_used <= w->text_cap);
    assert(o.data_used <= w->data_cap && o.rodata_used <= w->rodata_cap);
    assert(o.data_reloc_count <= w->data_reloc_cap);
    w->text_used = o.text_used;
    w->data_used = o.data_used;
    w->rodata_used = o.rodata_used;
    w->bss_used = o.bss_used;
    w->tbss_used = o.tbss_used;
    w->tdata_used = o.tdata_used;
    w->sym_count = o.sym_count;
    w->local_sym_count = o.local_sym_count;
    w->reloc_count = o.reloc_count;
    w->tls_reloc_count = o.tls_reloc_count;
    w->data_reloc_count = o.data_reloc_count;
    w->realign_fn_count = o.realign_fn_count;
    receive_span(fd,w->text,o.text_used);
    receive_span(fd,w->data_sec,o.data_used);
    receive_span(fd,w->rodata,o.rodata_used);
    receive_span(fd,w->syms,o.sym_count*sizeof(WfObjSym));
    receive_span(fd,w->relocs,o.reloc_count*sizeof(WfObjReloc));
    receive_span(fd,w->tls_relocs,o.tls_reloc_count*sizeof(WfObjReloc));
    receive_span(fd,w->data_relocs,o.data_reloc_count*sizeof(WfObjReloc));
    assert(!first_elf);
    receive_span(fd,&first_size,sizeof(first_size));
    first_elf = receive_allocated(fd,first_size);
    assert(first_elf);
}

static void independent_lowering(const WfEngine* s)
{
#ifdef DIAGNOSTIC_TRIAL
    // Error-only process, with nothing to return to a reference compilation.
    // In this configuration a successful unit would be a test error.
    run_private_walk(s);
    abort();
#endif
    assert(fflush(NULL) == 0);
    int fds[2];
    assert(pipe(fds) == 0);
    pid_t pid = fork();
    assert(pid >= 0);
    if (!pid)
    {
        assert(close(fds[0]) == 0);
        run_private_walk(s);
        assert(!job_count && !op_count && !s->emitting_deferred);
        send_trial(fds[1],&writer);
        assert(close(fds[1]) == 0 && fflush(stdout) == 0);
        _exit(0);
    }
    assert(close(fds[1]) == 0);
    receive_trial(fds[0],s);
    assert(close(fds[0]) == 0);
    pid_t result;
    int status;
    do result = waitpid(pid,&status,0); while (result == -1 && errno == EINTR);
    assert(result == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0);
    printf("isolated sealed_bytes=%u serial_jobs_so_far=%u\n",first_size,job_count);
    assert(!job_count && !op_count && !active && !s->emitting_deferred);
}
