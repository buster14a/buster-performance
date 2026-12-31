// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// In a disposable copy only. Include buster/tools/ci/suite_hash.h at file scope, then
// insert this after the declaration of built in wf_opt_codegen_read. One line for each
// attempted read. Hash the whole live binary module while its last function is still
// present, before the next function may reuse its storage. The length and checksum are
// part of the comparison. A refusal has no IR. No part of this runs in measured builds.
{
    if (built)
    {
        static uint8_t bytes[128u << 20];
        size_t length = 0u;
        if (!wf_opt_dump_bin(&cg->mod, bytes, sizeof(bytes), &length))
        {
            fprintf(stderr, "production IR did not fit\n");
            __builtin_trap();
        }
        SuiteHash digest;
        char hex[65];
        suite_hash_begin(&digest);
        suite_hash_add(&digest, bytes, length);
        suite_hash_end(&digest, hex);
        fprintf(stderr, "wf_stream %u %u %zu %s\n", fi, cg->mod.func_count, length, hex);
#ifdef BUSTER_WF_STREAM_BYTES
        if (fwrite(bytes, 1u, length, stdout) != length || fflush(stdout) != 0)
        {
            __builtin_trap();
        }
#endif
    }
    else
    {
        fprintf(stderr, "wf_stream %u refused %u\n", fi, mc->last_refused);
    }
}
