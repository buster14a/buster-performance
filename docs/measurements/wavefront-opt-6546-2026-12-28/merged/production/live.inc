// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Insert after the value of built has been established in wf_opt_codegen_read.
// For successful reads, serialize every byte while the module is live. The
// harness forwards stdout to a pipe and retains the diagnostic log on stderr.
{
    if (built)
    {
        static uint8_t snapshot[128u << 20];
        size_t length = 0u;
        if (!wf_opt_dump_bin(&cg->mod, snapshot, sizeof snapshot, &length) ||
            fprintf(stdout, "B %u %u %zu\n", fi, cg->mod.func_count, length) < 0 ||
            fwrite(snapshot, 1u, length, stdout) != length)
        {
            __builtin_trap();
        }
    }
    else if (fprintf(stdout, "R %u %u\n", fi, mc->last_refused) < 0)
    {
        __builtin_trap();
    }
    if (fflush(stdout) != 0)
    {
        __builtin_trap();
    }
}
