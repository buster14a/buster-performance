#!/usr/bin/env python3
"""
Trial C (#7195) independent fault-sensitivity proofs (BEFORE tightening -> TIGHTENED -> AFTER + honest restoration):
  Fault C-(i)  : C2 eagerly initializes glibc on plain "cc" entry (faults/c2-fault-eager-glibc.patch).
                 Still produces identical tiny_int_x.o -> byte equality misses it; probe_sym_hits no-start check catches it.
  Fault C-(ii) : Duplicate unit in 220-line list (00220.c replaced by duplicate 00001.c, count still 220).
                 BEFORE: launcher v1 exits 0 (MISSED). AFTER: hardened launcher v2 + comparator reject duplicate & SHA-256 mismatch.
  Fault C-(iii): Fake-success compiler returning 0 with NO object (and 0-byte object, plus identical exit-1 failure).
                 BEFORE: launcher v1 exits 0 (MISSED). AFTER: hardened launcher v2 + hardened comparator reject all three.
  Fault C-(iv) : Wrong C2 "ld" returning 0 without linking anything (faults/c2-fault-noop-ld.patch).
                 Isolated ld smoke check + probe_sym_hits(buster_ld_inproc_main) reject it despite rc=0.
"""
import hashlib
import os
import re
import shutil
import stat
import subprocess
import sys
import tempfile

ROOT = os.getcwd()
TA = os.path.join(ROOT, "build/evidence-7195/trial-a")
TC = os.path.join(ROOT, "build/evidence-7195/trial-c")
PROBE_SYM = os.path.join(TA, "tools/probe_sym_hits")

HONEST_C2 = os.path.join(TC, "bins/c2/buster")
FAULT_EAGER = os.path.join(TC, "faults/c2_fault_eager_glibc/buster")
FAULT_NOOP_LD = os.path.join(TC, "faults/c2_fault_noop_ld/buster")
LAUNCHER_V1 = os.path.join(TC, "faults/trial_c_perproc_ctest220_v1")
LAUNCHER_V2 = os.path.join(TC, "tools/trial_c_perproc_ctest220")
CMP_V2 = os.path.join(TC, "tools/compare_ctest220_and_tiny.py")
CTEST_LIST = os.path.join(TC, "matrices/ctest220.list")

def sha256(p):
    return hashlib.sha256(open(p, "rb").read()).hexdigest()

def probe_sym(binp, sym, args):
    p = subprocess.run([PROBE_SYM, sym, "--", binp] + args, capture_output=True, text=True)
    m = re.search(r"hits=(\d+)\s+execs=(\d+)\s+child_rc=(-?\d+)\s+child_sig=(-?\d+)", p.stdout)
    assert p.returncode == 0 and m, (sym, p.returncode, p.stdout, p.stderr)
    return int(m.group(1)), int(m.group(2)), int(m.group(3))

def compute_expected_inputs_sha(list_path):
    h = hashlib.sha256()
    for line in open(list_path, encoding="utf-8"):
        fp = line.strip()
        if not fp or fp.startswith("#"):
            continue
        raw = open(fp, "rb").read()
        h.update(f"{os.path.basename(fp)}\t{len(raw)}\n".encode("utf-8"))
        h.update(raw)
    return h.hexdigest()

def main():
    lines = []
    def pl(s=""):
        lines.append(s)
        print(s)

    overall_ok = True
    exp_sha = compute_expected_inputs_sha(CTEST_LIST)
    pl("# Trial C Independent Fault-Sensitivity Proofs (BEFORE -> TIGHTEN -> AFTER + Honest Restoration)")
    pl(f"  Honest C2 (pre-v2 baseline): {sha256(HONEST_C2)}")
    pl(f"  Fault C-(i) eager_glibc C2 : {sha256(FAULT_EAGER)}")
    pl(f"  Fault C-(iv) noop_ld C2    : {sha256(FAULT_NOOP_LD)}")
    pl(f"  Pinned ctest220 inputs SHA : {exp_sha}")

    with tempfile.TemporaryDirectory(prefix="tc_faults_") as td:
        tiny_c = os.path.join(td, "tiny_int_x.c")
        open(tiny_c, "w").write("int x;\n")

        # =========================================================================
        # FAULT C-(i): C2 eagerly initializes glibc on plain "cc" entry
        # =========================================================================
        pl("\n## 1. Fault C-(i): C2 Eagerly Initializes Glibc on Plain 'cc' Entry (faults/c2-fault-eager-glibc.patch)")
        o_hon = os.path.join(td, "tiny_honest.o")
        o_eag = os.path.join(td, "tiny_eager.o")
        subprocess.run([HONEST_C2, "cc", "-c", tiny_c, "-o", o_hon], check=True)
        subprocess.run([FAULT_EAGER, "cc", "-c", tiny_c, "-o", o_eag], check=True)
        eq_obj = (sha256(o_hon) == sha256(o_eag))
        pl(f"  [Byte-equality alone] tiny_int_x.o equal={eq_obj} ({sha256(o_eag)}) -> confirms byte equality alone misses eager glibc.")

        syms = ["wf_cc_start_glibc", "wf_cc_enter_glibc", "__libc_start_main"]
        f_hits = {s: probe_sym(FAULT_EAGER, s, ["cc", "-c", tiny_c, "-o", o_eag])[0] for s in syms}
        h_hits = {s: probe_sym(HONEST_C2,   s, ["cc", "-c", tiny_c, "-o", o_hon])[0] for s in syms}
        f_caught = any(v > 0 for v in f_hits.values())
        h_pass = all(v == 0 for v in h_hits.values())
        overall_ok = overall_ok and eq_obj and f_caught and h_pass
        pl(f"  [No-start ptrace check] fault  c2_fault_eager_glibc: hits={f_hits} -> {'CAUGHT (REJECT)' if f_caught else 'MISSED!'}")
        pl(f"  [No-start ptrace check] honest C2 (restored)       : hits={h_hits} -> {'PASS (ALL ZERO)' if h_pass else 'FAIL!'}")

        # =========================================================================
        # FAULT C-(ii): Duplicate valid unit in 220-line list (count still 220!)
        # =========================================================================
        pl("\n## 2. Fault C-(ii): Duplicate Valid Unit in 220-Line List (00220.c replaced by duplicate 00001.c, count == 220)")
        orig_entries = [l.strip() for l in open(CTEST_LIST) if l.strip()]
        assert len(orig_entries) == 220
        dup_entries = list(orig_entries[:-1]) + [orig_entries[0]]  # still 220 valid lines, 1 duplicate!
        dup_list = os.path.join(td, "dup_220.list")
        open(dup_list, "w").write("\n".join(dup_entries) + "\n")
        out_o = os.path.join(td, "dup_test.o")

        # BEFORE: launcher v1
        p_v1_dup = subprocess.run([LAUNCHER_V1, "--bin", HONEST_C2, "--list", dup_list, "--out", out_o, "--prefix", "cc", "--verify"],
                                  capture_output=True, text=True)
        pl(f"  [BEFORE — launcher v1] rc={p_v1_dup.returncode} (MISSED FAULT as expected!) stderr={p_v1_dup.stderr.strip()!r}")
        assert p_v1_dup.returncode == 0

        # AFTER: hardened launcher v2 (both duplicate detector AND --expect-inputs-sha256!)
        p_v2_dup = subprocess.run([LAUNCHER_V2, "--bin", HONEST_C2, "--list", dup_list, "--out", out_o, "--prefix", "cc",
                                   "--expect-inputs-sha256", exp_sha, "--verify"], capture_output=True, text=True)
        v2_dup_caught = (p_v2_dup.returncode != 0 and "DUPLICATE" in p_v2_dup.stderr)
        # Also test a wrong-content/swapped-order 220-unique-file list (swap first two lines -> still 220 unique, wrong pinned SHA!)
        swap_list = os.path.join(td, "swap_220.list")
        open(swap_list, "w").write("\n".join([orig_entries[1], orig_entries[0]] + orig_entries[2:]) + "\n")
        p_v2_swap = subprocess.run([LAUNCHER_V2, "--bin", HONEST_C2, "--list", swap_list, "--out", out_o, "--prefix", "cc",
                                    "--expect-inputs-sha256", exp_sha, "--verify"], capture_output=True, text=True)
        v2_swap_caught = (p_v2_swap.returncode != 0 and "SHA-256 mismatch" in p_v2_swap.stderr)

        # Also hardened comparator rejects dup_list!
        p_cmp_dup = subprocess.run(["python3", CMP_V2, "--list-file", dup_list, "--out-dir", os.path.join(td, "cmp_dup"), "--only-tiny"],
                                   capture_output=True, text=True)
        cmp_dup_caught = (p_cmp_dup.returncode == 2 and "duplicate" in p_cmp_dup.stderr)

        # Restored honest list PASSES launcher v2!
        p_v2_hon = subprocess.run([LAUNCHER_V2, "--bin", HONEST_C2, "--list", CTEST_LIST, "--out", out_o, "--prefix", "cc",
                                   "--expect-inputs-sha256", exp_sha, "--verify"], capture_output=True, text=True)
        v2_hon_pass = (p_v2_hon.returncode == 0 and f"inputs_sha256={exp_sha}" in p_v2_hon.stderr)

        overall_ok = overall_ok and v2_dup_caught and v2_swap_caught and cmp_dup_caught and v2_hon_pass
        pl(f"  [AFTER  — launcher v2 dup list ] rc={p_v2_dup.returncode} stderr={p_v2_dup.stderr.strip()!r} -> {'CAUGHT (REJECT)' if v2_dup_caught else 'MISSED!'}")
        pl(f"  [AFTER  — launcher v2 swap list] rc={p_v2_swap.returncode} stderr={p_v2_swap.stderr.strip()!r} -> {'CAUGHT (REJECT)' if v2_swap_caught else 'MISSED!'}")
        pl(f"  [AFTER  — comparator v2 dup    ] rc={p_cmp_dup.returncode} stderr={p_cmp_dup.stderr.strip()!r} -> {'CAUGHT (REJECT)' if cmp_dup_caught else 'MISSED!'}")
        pl(f"  [AFTER  — launcher v2 restored ] rc={p_v2_hon.returncode} stderr={p_v2_hon.stderr.strip().splitlines()[-1]!r} -> {'PASS' if v2_hon_pass else 'FAIL!'}")

        # =========================================================================
        # FAULT C-(iii): Fake-success program returning 0 with NO object / 0-byte / identical fail
        # =========================================================================
        pl("\n## 3. Fault C-(iii): Fake-Success Returning 0 Without Object / Empty Object / Identical Fail")
        fake_noobj = os.path.join(td, "fake_exit0_no_obj.sh")
        open(fake_noobj, "w").write("#!/bin/sh\nexit 0\n")
        os.chmod(fake_noobj, 0o755)

        fake_empty = os.path.join(td, "fake_exit0_empty_obj.sh")
        open(fake_empty, "w").write("#!/bin/sh\nout=''\nprev=''\nfor a in \"$@\"; do\n  if [ \"$prev\" = '-o' ]; then out=\"$a\"; fi\n  prev=\"$a\"\ndone\n: > \"$out\"\nexit 0\n")
        os.chmod(fake_empty, 0o755)

        fake_fail1 = os.path.join(td, "fake_exit1.sh")
        open(fake_fail1, "w").write("#!/bin/sh\necho 'synthetic failure' >&2\nexit 1\n")
        os.chmod(fake_fail1, 0o755)

        # BEFORE: launcher v1 on fake_exit0_no_obj.sh -> EXITS 0 (MISSED!)
        p_v1_fake = subprocess.run([LAUNCHER_V1, "--bin", fake_noobj, "--list", CTEST_LIST, "--out", out_o, "--prefix", "cc"],
                                   capture_output=True, text=True)
        pl(f"  [BEFORE — launcher v1 fake exit 0 no obj] rc={p_v1_fake.returncode} (MISSED FAULT as expected!)")
        assert p_v1_fake.returncode == 0

        # AFTER: launcher v2 catches both no-object AND 0-byte empty object!
        p_v2_noobj = subprocess.run([LAUNCHER_V2, "--bin", fake_noobj, "--list", CTEST_LIST, "--out", out_o, "--prefix", "cc",
                                     "--expect-inputs-sha256", exp_sha], capture_output=True, text=True)
        p_v2_empty = subprocess.run([LAUNCHER_V2, "--bin", fake_empty, "--list", CTEST_LIST, "--out", out_o, "--prefix", "cc",
                                     "--expect-inputs-sha256", exp_sha], capture_output=True, text=True)
        ok_noobj = (p_v2_noobj.returncode != 0 and "missing, empty, or non-ELF" in p_v2_noobj.stderr)
        ok_empty = (p_v2_empty.returncode != 0 and "missing, empty, or non-ELF" in p_v2_empty.stderr)

        # AFTER: hardened comparator catches fake_noobj, fake_empty, AND identical exit-1 failure!
        p_cmp_noobj = subprocess.run(["python3", CMP_V2, "--override-all-drivers", fake_noobj, "--only-tiny", "--out-dir", os.path.join(td, "cmp_noobj")],
                                     capture_output=True, text=True)
        p_cmp_empty = subprocess.run(["python3", CMP_V2, "--override-all-drivers", fake_empty, "--only-tiny", "--out-dir", os.path.join(td, "cmp_empty")],
                                     capture_output=True, text=True)
        p_cmp_fail1 = subprocess.run(["python3", CMP_V2, "--override-all-drivers", fake_fail1, "--only-tiny", "--out-dir", os.path.join(td, "cmp_fail1")],
                                     capture_output=True, text=True)
        ok_cno = (p_cmp_noobj.returncode == 2 and "HARNESS_FAIL_INVALID_OR_REJECTED" in p_cmp_noobj.stdout)
        ok_cem = (p_cmp_empty.returncode == 2 and "HARNESS_FAIL_INVALID_OR_REJECTED" in p_cmp_empty.stdout)
        ok_cf1 = (p_cmp_fail1.returncode == 2 and "HARNESS_FAIL_INVALID_OR_REJECTED" in p_cmp_fail1.stdout)

        overall_ok = overall_ok and ok_noobj and ok_empty and ok_cno and ok_cem and ok_cf1
        pl(f"  [AFTER  — launcher v2 fake no-obj      ] rc={p_v2_noobj.returncode} stderr={p_v2_noobj.stderr.strip()!r} -> {'CAUGHT (REJECT)' if ok_noobj else 'MISSED!'}")
        pl(f"  [AFTER  — launcher v2 fake 0-byte obj  ] rc={p_v2_empty.returncode} stderr={p_v2_empty.stderr.strip()!r} -> {'CAUGHT (REJECT)' if ok_empty else 'MISSED!'}")
        pl(f"  [AFTER  — comparator v2 fake no-obj    ] rc={p_cmp_noobj.returncode} -> {'CAUGHT (REJECT)' if ok_cno else 'MISSED!'}")
        pl(f"  [AFTER  — comparator v2 fake 0-byte obj] rc={p_cmp_empty.returncode} -> {'CAUGHT (REJECT)' if ok_cem else 'MISSED!'}")
        pl(f"  [AFTER  — comparator v2 ident exit 1   ] rc={p_cmp_fail1.returncode} -> {'CAUGHT (REJECT)' if ok_cf1 else 'MISSED!'}")

        # =========================================================================
        # FAULT C-(iv): Wrong C2 "ld" returning 0 without linking anything
        # =========================================================================
        pl("\n## 4. Fault C-(iv): Wrong C2 'ld' Returning 0 Without Linking Anything (faults/c2-fault-noop-ld.patch)")
        f_helper_c = os.path.join(td, "ld_h.c")
        f_start_c = os.path.join(td, "ld_s.c")
        open(f_helper_c, "w").write("int trial_c2_code(int a, int b) { return a + b; }\n")
        open(f_start_c, "w").write(
            "extern int trial_c2_code(int a, int b);\n"
            "void _start(void) {\n"
            "    long c = trial_c2_code(20, 22);\n"
            "    __asm__ volatile(\"syscall\" : : \"a\"(231L), \"D\"(c) : \"rcx\", \"r11\", \"memory\");\n"
            "    for (;;) {}\n"
            "}\n"
        )
        oh, os_o = os.path.join(td, "ld_h.o"), os.path.join(td, "ld_s.o")
        subprocess.run([HONEST_C2, "cc", "-O0", "-c", f_helper_c, "-o", oh], check=True)
        subprocess.run([HONEST_C2, "cc", "-O0", "-c", f_start_c, "-o", os_o], check=True)

        # Test fault noop_ld in isolated empty dir
        iso_f = os.path.join(td, "iso_noop_ld")
        os.makedirs(iso_f)
        f_bin = os.path.join(iso_f, "buster")
        shutil.copy2(FAULT_NOOP_LD, f_bin)
        out_f_exe = os.path.join(td, "noop_ld_exe")
        pf = subprocess.run([f_bin, "ld", "-static", "-e", "_start", os_o, oh, "-o", out_f_exe], capture_output=True, text=True)
        f_ld_exists = os.path.exists(out_f_exe)
        f_ld_hits, _, _ = probe_sym(FAULT_NOOP_LD, "buster_ld_inproc_main", ["ld", "-static", "-e", "_start", os_o, oh, "-o", out_f_exe])
        f_ld_caught = (pf.returncode == 0 and not f_ld_exists and f_ld_hits == 0)

        # Test restored honest C2 in isolated empty dir
        iso_h = os.path.join(td, "iso_honest_ld")
        os.makedirs(iso_h)
        h_bin = os.path.join(iso_h, "buster")
        shutil.copy2(HONEST_C2, h_bin)
        out_h_exe = os.path.join(td, "honest_ld_exe")
        ph = subprocess.run([h_bin, "ld", "-static", "-e", "_start", os_o, oh, "-o", out_h_exe], capture_output=True, text=True)
        h_ld_exists = os.path.exists(out_h_exe)
        h_run_rc = subprocess.run([out_h_exe]).returncode if h_ld_exists else -1
        h_ld_hits, _, _ = probe_sym(HONEST_C2, "buster_ld_inproc_main", ["ld", "-static", "-e", "_start", os_o, oh, "-o", out_h_exe])
        h_ld_pass = (ph.returncode == 0 and h_ld_exists and h_run_rc == 42 and h_ld_hits == 1)

        overall_ok = overall_ok and f_ld_caught and h_ld_pass
        pl(f"  [Link proof] fault  c2_fault_noop_ld: ld_rc={pf.returncode} out_exists={f_ld_exists} buster_ld_inproc_main_hits={f_ld_hits} -> {'CAUGHT (REJECT)' if f_ld_caught else 'MISSED!'}")
        pl(f"  [Link proof] honest C2 (restored)   : ld_rc={ph.returncode} out_exists={h_ld_exists} exec_rc={h_run_rc} buster_ld_inproc_main_hits={h_ld_hits} -> {'PASS' if h_ld_pass else 'FAIL!'}")

    pl(f"\n=== TRIAL C FAULT SENSITIVITY OVERALL: {'PASS' if overall_ok else 'FAIL'} ===")
    open(os.path.join(TC, "probes/trial-c-fault-sensitivity-proofs.txt"), "w").write("\n".join(lines) + "\n")
    sys.exit(0 if overall_ok else 1)

if __name__ == "__main__":
    main()
