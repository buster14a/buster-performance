#!/usr/bin/env python3
"""
Trial C (#7195) source patcher on top of verified cc-first A4R (trial-a/a4r, 91486dbd556d2d5ac32e53f1d38d5bed1f7db50e).

Modes:
  c1 : A4R + literal first word argv[1] == "cc" selecting cc and stripping it before parsing
       (preserving A4R startup, static front, first read, --wf-opt in-process dispatch, and untouched wf_cc_entry_sp).
  c2 : C1 + actual #7014 buster-ld code linked into the SAME ELF (no external execve, no second compiler copy),
       callable via literal first word argv[1] == "ld" after CPU tier check + late glibc start (wf_cc_start_glibc).
"""
import os
import sys

def sub(path, old, new, count=1):
    s = open(path, encoding="utf-8").read()
    got = s.count(old)
    assert got == count, f"{path}: expected {count} occurrences of {old[:80]!r}, got {got}"
    open(path, "w", encoding="utf-8").write(s.replace(old, new, count))

def apply_c1(root):
    cc_path = os.path.join(root, "src/buster/app/cc.c")
    old_sig = (
        "// The driver: entered by wf_cc_start before glibc has initialised, or by main after it has (app/cc_start.c).\n"
        "static int wf_cc_main(int argc, char** argv)\n"
        "{\n"
    )
    new_sig = (
        "// Inner cc driver body (inlined into wf_cc_main so wf_cc_main keeps its cc.order slot and cc.layout profile).\n"
        "static inline __attribute__((always_inline)) int wf_cc_main_body(int argc, char** argv)\n"
        "{\n"
    )
    sub(cc_path, old_sig, new_sig, 1)

    old_end = (
        "        }\n"
        "    }\n"
        "    }\n"
        "    return result;\n"
        "}\n"
    )
    new_end = (
        "        }\n"
        "    }\n"
        "    }\n"
        "    return result;\n"
        "}\n\n"
        "// Trial C1: literal first word \"cc\" selects the cc driver and is stripped before parsing without\n"
        "// mutating wf_cc_entry_sp (preserving late glibc start-up frame and zero glibc on plain compiles).\n"
        "static int wf_cc_main(int argc, char** argv)\n"
        "{\n"
        "    int result = 1;\n"
        "    if (BUSTER_LIKELY(argc >= 2 && argv[1][0] == 'c' && argv[1][1] == 'c' && argv[1][2] == '\\0'))\n"
        "    {\n"
        "        char* stack_argv[256];\n"
        "        char** sub_argv = stack_argv;\n"
        "        const int sub_argc = argc - 1;\n"
        "        if (BUSTER_UNLIKELY(sub_argc >= 256))\n"
        "        {\n"
        "            sub_argv = (char**)malloc((size_t)(sub_argc + 1) * sizeof(char*));\n"
        "        }\n"
        "        if (BUSTER_LIKELY(sub_argv != NULL))\n"
        "        {\n"
        "            sub_argv[0] = argv[0];\n"
        "            for (int si = 1; si < sub_argc; si += 1)\n"
        "            {\n"
        "                sub_argv[si] = argv[si + 1];\n"
        "            }\n"
        "            sub_argv[sub_argc] = NULL;\n"
        "            result = wf_cc_main_body(sub_argc, sub_argv);\n"
        "            if (BUSTER_UNLIKELY(sub_argv != stack_argv))\n"
        "            {\n"
        "                free(sub_argv);\n"
        "            }\n"
        "        }\n"
        "    }\n"
        "    else\n"
        "    {\n"
        "        fprintf(stderr, \"usage: buster cc [options] -c input.c [-o output.o]\\n\");\n"
        "    }\n"
        "    return result;\n"
        "}\n"
    )
    sub(cc_path, old_end, new_end, 1)

def apply_c2(root):
    # 1. Patch src/buster/app/cc.c (on top of C1) to add cold in-process "ld" dispatch
    cc_path = os.path.join(root, "src/buster/app/cc.c")
    old_c1_main = (
        "// Trial C1: literal first word \"cc\" selects the cc driver and is stripped before parsing without\n"
        "// mutating wf_cc_entry_sp (preserving late glibc start-up frame and zero glibc on plain compiles).\n"
        "static int wf_cc_main(int argc, char** argv)\n"
    )
    new_c2_prefix = (
        "extern int buster_ld_inproc_main(int argc, char** argv);\n\n"
        "// Trial C2: cold in-process linker entry. CPU tier was already verified at wf_cc_start_c (or wf_cc_main_checked);\n"
        "// start glibc late if still uninitialized, strip literal \"ld\", and invoke the linked-in #7014 buster-ld directly.\n"
        "BUSTER_WF_COLD\n"
        "static __attribute__((noinline)) int wf_cc_run_ld_inproc_cold(int argc, char** argv)\n"
        "{\n"
        "    int result = 1;\n"
        "    if (wf_libc_late)\n"
        "    {\n"
        "        wf_cc_start_glibc();\n"
        "    }\n"
        "    const int sub_argc = argc - 1;\n"
        "    char** const sub_argv = (char**)malloc((size_t)(sub_argc + 1) * sizeof(char*));\n"
        "    if (sub_argv != NULL)\n"
        "    {\n"
        "        sub_argv[0] = argv[0];\n"
        "        for (int si = 1; si < sub_argc; si += 1)\n"
        "        {\n"
        "            sub_argv[si] = argv[si + 1];\n"
        "        }\n"
        "        sub_argv[sub_argc] = NULL;\n"
        "        result = buster_ld_inproc_main(sub_argc, sub_argv);\n"
        "        free(sub_argv);\n"
        "    }\n"
        "    return result;\n"
        "}\n\n"
        "// Trial C2: literal first word \"cc\" (hot path, zero glibc) or \"ld\" (cold path, late glibc + in-process #7014 buster-ld).\n"
        "static int wf_cc_main(int argc, char** argv)\n"
    )
    sub(cc_path, old_c1_main, new_c2_prefix, 1)

    old_else = (
        "    else\n"
        "    {\n"
        "        fprintf(stderr, \"usage: buster cc [options] -c input.c [-o output.o]\\n\");\n"
        "    }\n"
    )
    new_else = (
        "    else if (argc >= 2 && argv[1][0] == 'l' && argv[1][1] == 'd' && argv[1][2] == '\\0')\n"
        "    {\n"
        "        result = wf_cc_run_ld_inproc_cold(argc, argv);\n"
        "    }\n"
        "    else\n"
        "    {\n"
        "        fprintf(stderr, \"usage: buster <cc|ld> [options...]\\n\");\n"
        "    }\n"
    )
    sub(cc_path, old_else, new_else, 1)

    # 2. Patch src/buster/app/ld.c minimally so compiling src/buster/unity/buster-ld.c with
    #    -DBUSTER_TRIAL_C2_INPROC_LD=1 exports buster_ld_inproc_main without duplicate main/entry/__wrap_*.
    ld_path = os.path.join(root, "src/buster/app/ld.c")
    sub(
        ld_path,
        "#if defined(BUSTER_HOST_STATIC) && BUSTER_HOST_STATIC\n",
        "#if defined(BUSTER_HOST_STATIC) && BUSTER_HOST_STATIC && !defined(BUSTER_TRIAL_C2_INPROC_LD)\n",
        1,
    )
    sub(
        ld_path,
        "// Baseline x86-64 before glibc starts until the CPU is known to run this build's version of the linker (#5672,\n",
        "#ifdef BUSTER_TRIAL_C2_INPROC_LD\n"
        "int buster_ld_inproc_main(int argc, char** argv);\n"
        "int buster_ld_inproc_main(int argc, char** argv)\n"
        "{\n"
        "    return buster_ld_main(argc, argv);\n"
        "}\n"
        "#else\n"
        "// Baseline x86-64 before glibc starts until the CPU is known to run this build's version of the linker (#5672,\n",
        1,
    )
    s_ld = open(ld_path, encoding="utf-8").read()
    assert s_ld.endswith("    return result;\n}\n")
    open(ld_path, "w", encoding="utf-8").write(s_ld + "#endif\n")

if __name__ == "__main__":
    mode = sys.argv[2]
    if mode == "c1":
        apply_c1(sys.argv[1])
    elif mode == "c2":
        apply_c2(sys.argv[1])
    else:
        raise ValueError(mode)
