// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Use the original start check with an empty search path in a private namespace.
// The full gate supplies the positive cases with the real emulator.
#undef main

int main(int argc, char** argv)
{
    WfGateCfg cfg = { 0 };
    bool ok = argc == 3 && wf_guard_supported() && wf_guard_start() && !setenv("PATH", "/tmp/no-programs", 1);
    strcpy(cfg.repo, ".");
    for (unsigned arch = 0; ok && arch < 2; arch += 1)
    {
        cfg.host_v3 = arch == 1;
        cfg.require_qemu = true;
        const char* const exe = argv[1 + arch];
        const char* const id = arch ? "AVX2 driver" : "vector driver";
        ok = access(exe, X_OK) == 0 &&
             !wf_host_start_emulated(&cfg, id, exe, "/tmp/probe", "/tmp/log");
        // Rule out failure to run the shell. Only status 77 can satisfy both cases.
        cfg.require_qemu = false;
        ok = ok && wf_host_start_emulated(&cfg, id, exe, "/tmp/probe", "/tmp/log");
    }
    if (wf_guard_pid > 0)
    {
        wf_guard_stop();
    }
    puts(ok ? "missing QEMU control PASS" : "missing QEMU control FAIL");
    return ok ? 0 : 1;
}
