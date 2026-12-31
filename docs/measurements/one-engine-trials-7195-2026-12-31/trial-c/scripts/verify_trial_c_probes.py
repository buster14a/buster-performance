#!/usr/bin/env python3
"""
Trial C (#7195) comprehensive functional, reachability, zero-execve, no-libc/no-opt/no-ld,
error-state, and ELF segment/page/symbol verification suite (minipc only, zero timings).
"""
import hashlib
import math
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.getcwd()
TA = os.path.join(ROOT, "build/evidence-7195/trial-a")
TC = os.path.join(ROOT, "build/evidence-7195/trial-c")
PROBE_SYM = os.path.join(TA, "tools/probe_sym_hits")
MODE_PROBE_C = os.path.join(ROOT, "build/evidence-7195/mode_probe.c")
LLVM_CLANG = "<TOOLCHAIN>/bin/clang"

A6_COMM = os.path.join(TA, "bins/a6_committed/buster-cc")
A6_FRESH = os.path.join(TA, "bins/a6/buster-cc")
C0_BIN = os.path.join(TA, "bins/a4r/buster-cc")
C1_BIN = os.path.join(TC, "bins/c1/buster")
C2_BIN = os.path.join(TC, "bins/c2/buster")

def sha256(p):
    return hashlib.sha256(open(p, "rb").read()).hexdigest()

def count_execve(cmd, cwd=None):
    scmd = ["strace", "-f", "-e", "trace=execve", "-o", "/dev/stdout", "--"] + cmd
    # Wait: writing strace to a temp file avoids mixing program stdout with strace!
    with tempfile.NamedTemporaryFile(prefix="strace_", delete=False) as tf:
        spath = tf.name
    try:
        p = subprocess.run(["strace", "-f", "-e", "trace=execve", "-o", spath, "--"] + cmd,
                           cwd=cwd, capture_output=True, text=True)
        slog = open(spath, encoding="utf-8", errors="replace").read()
        exec_lines = [l for l in slog.splitlines() if "execve(" in l]
        return p, len(exec_lines), exec_lines
    finally:
        if os.path.exists(spath):
            os.unlink(spath)

def run_probe_syms(binp, syms, args):
    hits = {}
    child_rc = 0
    exec_cnt = 1
    ok_all = True
    for sym in syms:
        cmd = [PROBE_SYM, sym, "--", binp] + args
        p = subprocess.run(cmd, capture_output=True, text=True)
        m = re.search(r"sym=(\S+)\s+addr=0x[0-9a-f]+\s+hits=(\d+)\s+execs=(\d+)\s+child_rc=(-?\d+)\s+child_sig=(-?\d+)", p.stdout)
        if p.returncode != 0 or not m:
            ok_all = False
            hits[sym] = -1
        else:
            hits[sym] = int(m.group(2))
            exec_cnt = max(exec_cnt, int(m.group(3)))
            child_rc = int(m.group(4))
            if int(m.group(5)) != 0:
                ok_all = False
    return (0 if ok_all else 1), child_rc, exec_cnt, hits, "", ""

def parse_elf_audit(binp):
    ph = subprocess.check_output(["readelf", "-lW", binp], text=True)
    sh = subprocess.check_output(["readelf", "-SW", binp], text=True)
    nm = subprocess.check_output(["nm", "--defined-only", binp], text=True)
    loads = []
    for line in ph.splitlines():
        s = line.strip()
        if s.startswith("LOAD "):
            parts = s.split()
            # LOAD Offset VirtAddr PhysAddr FileSiz MemSiz Flg Align
            # Note: Flg can be 'R', 'R E', 'RW' (1 or 2 tokens!)
            off = int(parts[1], 16)
            vaddr = int(parts[2], 16)
            filesz = int(parts[4], 16)
            memsz = int(parts[5], 16)
            align = int(parts[-1], 16)
            flg = " ".join(parts[6:-1])
            loads.append((off, vaddr, filesz, memsz, flg, align))
    secs = {}
    for line in sh.splitlines():
        m = re.match(r"^\s*\[\s*\d+\]\s+(\.\S+)\s+\S+\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)", line)
        if m:
            secs[m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16), int(m.group(4), 16))
    syms = set()
    for line in nm.splitlines():
        ps = line.split()
        if len(ps) >= 3:
            syms.add(ps[-1])
    return loads, secs, syms, ph, sh

def main():
    lines = []
    def pl(s=""):
        lines.append(s)
        print(s)

    overall_ok = True
    pl("# Trial C Functional, Reachability, Zero-Execve, No-Libc/No-Opt/No-Ld & ELF Verification")

    with tempfile.TemporaryDirectory(prefix="tc_probes_") as td:
        # Copy C1 and C2 into isolated empty subdirectories with ZERO sibling binaries!
        iso_c1_dir = os.path.join(td, "iso_c1")
        iso_c2_dir = os.path.join(td, "iso_c2")
        os.makedirs(iso_c1_dir)
        os.makedirs(iso_c2_dir)
        iso_c1 = os.path.join(iso_c1_dir, "buster")
        iso_c2 = os.path.join(iso_c2_dir, "buster")
        shutil.copy2(C1_BIN, iso_c1)
        shutil.copy2(C2_BIN, iso_c2)
        assert os.listdir(iso_c1_dir) == ["buster"]
        assert os.listdir(iso_c2_dir) == ["buster"]

        # =========================================================================
        # 1. ISOLATED C2 "ld" SMOKE LINKS (NO SIBLINGS, ZERO CHILD EXECS)
        # =========================================================================
        pl("\n## 1. Isolated C2 In-Process Linker ('ld') Smoke Tests (No Sibling Binaries, strace execve)")

        # 1a. Freestanding multi-object static ELF executable linked directly by C2 ld
        f_helper_c = os.path.join(td, "ld_helper.c")
        f_start_c = os.path.join(td, "ld_start.c")
        open(f_helper_c, "w").write("int trial_c2_exit_code(int a, int b) { return a + b; }\n")
        open(f_start_c, "w").write(
            "extern int trial_c2_exit_code(int a, int b);\n"
            "static void raw_write(const char* s, unsigned long n) {\n"
            "    long r;\n"
            "    __asm__ volatile(\"syscall\" : \"=a\"(r) : \"a\"(1L), \"D\"(1L), \"S\"(s), \"d\"(n) : \"rcx\", \"r11\", \"memory\");\n"
            "}\n"
            "static void raw_exit(int code) {\n"
            "    __asm__ volatile(\"syscall\" : : \"a\"(231L), \"D\"((long)code) : \"rcx\", \"r11\", \"memory\");\n"
            "    for (;;) {}\n"
            "}\n"
            "void _start(void) {\n"
            "    raw_write(\"C2_LD_FREESTANDING_OK\\n\", 22);\n"
            "    raw_exit(trial_c2_exit_code(20, 22));\n"
            "}\n"
        )
        o_helper = os.path.join(td, "ld_helper.o")
        o_start = os.path.join(td, "ld_start.o")
        out_free = os.path.join(td, "smoke_free_exe")
        # Compile both objects with isolated C2 cc!
        p_c1, ex_c1, _ = count_execve([iso_c2, "cc", "-O0", "-c", f_helper_c, "-o", o_helper])
        p_c2, ex_c2, _ = count_execve([iso_c2, "cc", "-O0", "-c", f_start_c, "-o", o_start])
        assert p_c1.returncode == 0 and ex_c1 == 1
        assert p_c2.returncode == 0 and ex_c2 == 1

        # Link with isolated C2 ld -static -e _start (ZERO sibling binaries in iso_c2_dir!)
        p_lk, ex_lk, ex_lk_lines = count_execve([iso_c2, "ld", "-static", "-e", "_start", o_start, o_helper, "-o", out_free])
        pl(f"  [Smoke 1: freestanding static link] rc={p_lk.returncode} execve_count={ex_lk} out_exists={os.path.exists(out_free)}")
        if p_lk.stderr.strip():
            pl(f"    stderr: {p_lk.stderr.strip()}")
        run_free = subprocess.run([out_free], capture_output=True, text=True) if os.path.exists(out_free) else None
        ok1 = (p_lk.returncode == 0 and ex_lk == 1 and run_free is not None and
               run_free.returncode == 42 and run_free.stdout == "C2_LD_FREESTANDING_OK\n")
        overall_ok = overall_ok and ok1
        pl(f"    executed linked binary: rc={run_free.returncode if run_free else -1} stdout={(run_free.stdout if run_free else None)!r} -> {'PASS' if ok1 else 'FAIL'}")
        pl(f"    strace execve trace ({ex_lk} total): {ex_lk_lines}")

        # 1b. Real glibc-linked C main() executable (extract exact CRT/libc link args via clang -###, invoke isolated C2 ld directly!)
        f_main_c = os.path.join(td, "ld_main.c")
        open(f_main_c, "w").write(
            "#include <stdio.h>\n"
            "extern int trial_c2_exit_code(int a, int b);\n"
            "int main(void) { printf(\"C2_LD_GLIBC_OK %d\\n\", trial_c2_exit_code(20, 22)); return 0; }\n"
        )
        o_main = os.path.join(td, "ld_main.o")
        out_glibc = os.path.join(td, "smoke_glibc_exe")
        p_cm, ex_cm, _ = count_execve([iso_c2, "cc", "-O0", "-c", f_main_c, "-o", o_main])
        assert p_cm.returncode == 0 and ex_cm == 1
        # Ask clang -### for the exact system linker argv for o_main + o_helper -> out_glibc
        probe_ld_cmd = subprocess.run([LLVM_CLANG, "-###", "-no-pie", o_main, o_helper, "-o", out_glibc],
                                      capture_output=True, text=True)
        ld_args = None
        for ln in probe_ld_cmd.stderr.splitlines():
            if o_main in ln and out_glibc in ln and ("/ld" in ln or "ld.lld" in ln or "ld\"" in ln):
                import shlex
                toks = shlex.split(ln.strip())
                # Drop argv[0] (system ld path)
                ld_args = toks[1:]
                break
        assert ld_args is not None, f"Could not extract system ld args from clang -###:\n{probe_ld_cmd.stderr}"
        p_lkg, ex_lkg, ex_lkg_lines = count_execve([iso_c2, "ld"] + ld_args)
        run_glibc = subprocess.run([out_glibc], capture_output=True, text=True) if os.path.exists(out_glibc) else None
        ok2 = (p_lkg.returncode == 0 and ex_lkg == 1 and run_glibc is not None and
               run_glibc.returncode == 0 and run_glibc.stdout == "C2_LD_GLIBC_OK 42\n")
        overall_ok = overall_ok and ok2
        pl(f"  [Smoke 2: glibc dynamic link] rc={p_lkg.returncode} execve_count={ex_lkg} out_exists={os.path.exists(out_glibc)}")
        if p_lkg.stderr.strip():
            pl(f"    stderr: {p_lkg.stderr.strip()}")
        pl(f"    executed linked binary: rc={run_glibc.returncode if run_glibc else -1} stdout={(run_glibc.stdout if run_glibc else None)!r} -> {'PASS' if ok2 else 'FAIL'}")

        # 1c. Honest C2 ld error probes (zero child execs, nonzero exit, diagnostic on stderr, no broken output file)
        bad_out1 = os.path.join(td, "bad_ld_out1")
        p_err1, ex_err1, _ = count_execve([iso_c2, "ld", os.path.join(td, "nonexistent_7195.o"), "-o", bad_out1])
        ok_e1 = (p_err1.returncode != 0 and ex_err1 == 1 and not os.path.exists(bad_out1) and len(p_err1.stderr.strip()) > 0)
        bad_out2 = os.path.join(td, "bad_ld_out2")
        p_err2, ex_err2, _ = count_execve([iso_c2, "ld", "--definitely-unknown-flag-7195", "-o", bad_out2])
        ok_e2 = (p_err2.returncode != 0 and ex_err2 == 1 and not os.path.exists(bad_out2) and len(p_err2.stderr.strip()) > 0)
        overall_ok = overall_ok and ok_e1 and ok_e2
        pl(f"  [Smoke 3a: ld missing file] rc={p_err1.returncode} execve={ex_err1} out_exists={os.path.exists(bad_out1)} stderr={p_err1.stderr.strip()!r} -> {'PASS' if ok_e1 else 'FAIL'}")
        pl(f"  [Smoke 3b: ld unknown flag] rc={p_err2.returncode} execve={ex_err2} out_exists={os.path.exists(bad_out2)} stderr={p_err2.stderr.strip()!r} -> {'PASS' if ok_e2 else 'FAIL'}")

        # =========================================================================
        # 2. STANDALONE --wf-opt -O2 --opt-list & -o --wf-opt OPERAND SAFETY
        # =========================================================================
        pl("\n## 2. Standalone --wf-opt -O2 --opt-list & -o --wf-opt Operand Safety (Isolated Copies)")
        # Reference hashes from C0=A4R
        ref_plain_o = os.path.join(td, "ref_plain.o")
        ref_opt_o = os.path.join(td, "ref_opt.o")
        subprocess.run([C0_BIN, "-O0", "-c", MODE_PROBE_C, "-o", ref_plain_o], check=True)
        subprocess.run([C0_BIN, "--wf-opt", "-O2", "-c", MODE_PROBE_C, "-o", ref_opt_o], check=True)
        ref_plain_sha = sha256(ref_plain_o)
        ref_opt_sha = sha256(ref_opt_o)
        assert ref_plain_sha != ref_opt_sha
        pl(f"  Reference C0=A4R plain sha256={ref_plain_sha}")
        pl(f"  Reference C0=A4R --wf-opt -O2 sha256={ref_opt_sha}")

        for label, ibin in [("C1", iso_c1), ("C2", iso_c2)]:
            # 2a. --wf-opt -O2 --opt-list
            oo = os.path.join(td, f"{label}_opt.o")
            po, exo, _ = count_execve([ibin, "cc", "--wf-opt", "-O2", "--opt-list", "-c", MODE_PROBE_C, "-o", oo])
            ok_opt = (po.returncode == 0 and exo == 1 and os.path.exists(oo) and sha256(oo) == ref_opt_sha and "wf_opt_yes optimized" in po.stderr)
            overall_ok = overall_ok and ok_opt
            pl(f"  [{label} cc --wf-opt -O2 --opt-list] rc={po.returncode} execve={exo} sha_eq_A4R_opt={sha256(oo)==ref_opt_sha} stderr={po.stderr.strip()!r} -> {'PASS' if ok_opt else 'FAIL'}")

            # 2b. Plain -O2 WITHOUT --wf-opt must stay plain direct cc (honest cc mode!)
            op2 = os.path.join(td, f"{label}_plain_O2.o")
            pp2, exp2, _ = count_execve([ibin, "cc", "-O2", "-c", MODE_PROBE_C, "-o", op2])
            ok_p2 = (pp2.returncode == 0 and exp2 == 1 and sha256(op2) == ref_plain_sha)
            overall_ok = overall_ok and ok_p2
            pl(f"  [{label} cc -O2 (no --wf-opt)]       rc={pp2.returncode} execve={exp2} sha_eq_plain={sha256(op2)==ref_plain_sha} -> {'PASS' if ok_p2 else 'FAIL'}")

            # 2c. Bare `-o --wf-opt` as output operand must stay plain cc and write literal file `--wf-opt`
            opdir = os.path.join(td, f"operand_{label}")
            os.makedirs(opdir)
            p_op, ex_op, _ = count_execve([ibin, "cc", "-c", MODE_PROBE_C, "-o", "--wf-opt"], cwd=opdir)
            lit_out = os.path.join(opdir, "--wf-opt")
            ok_op = (p_op.returncode == 0 and ex_op == 1 and os.path.exists(lit_out) and sha256(lit_out) == ref_plain_sha)
            overall_ok = overall_ok and ok_op
            pl(f"  [{label} cc -c ... -o --wf-opt]      rc={p_op.returncode} execve={ex_op} lit_exists={os.path.exists(lit_out)} sha_eq_plain={sha256(lit_out)==ref_plain_sha if os.path.exists(lit_out) else False} -> {'PASS' if ok_op else 'FAIL'}")

        # =========================================================================
        # 3. NO-OPTIMIZER / NO-LINKER / NO-GLIBC PROOFS VIA PTRACE (probe_sym_hits)
        # =========================================================================
        pl("\n## 3. Ptrace Symbol-Hit Proof: Zero Optimizer / Linker / Glibc Init on Plain Tiny & Normal C")
        tiny_c = os.path.join(td, "tiny_int_x.c")
        open(tiny_c, "w").write("int x;\n")

        c01_syms = ["wf_opt_init_cold", "wf_cc_run_opt_inproc_cold", "wf_cc_start_glibc", "wf_cc_enter_glibc", "__libc_start_main"]
        c2_syms = c01_syms + ["wf_cc_run_ld_inproc_cold", "buster_ld_inproc_main", "run_foreign_link", "foreign_link_relocations_range_checked"]

        for label, binp, prefix, syms in [
            ("C0=A4R", C0_BIN, [],     c01_syms),
            ("C1",     C1_BIN, ["cc"], c01_syms),
            ("C2",     C2_BIN, ["cc"], c2_syms),
        ]:
            for inp_name, inp_path in [("tiny_int_x.c", tiny_c), ("mode_probe.c", MODE_PROBE_C)]:
                out_p = os.path.join(td, f"ps_{label}_{inp_name}.o")
                prc, crc, ec, hits, _, err = run_probe_syms(binp, syms, prefix + ["-c", inp_path, "-o", out_p])
                all_zero = (prc == 0 and crc == 0 and ec == 1 and all(hits.get(s, -1) == 0 for s in syms))
                overall_ok = overall_ok and all_zero
                pl(f"  [{label:6s} plain {inp_name:12s}] rc={crc} execve={ec} hits={hits} -> {'PASS (ALL ZERO)' if all_zero else 'FAIL'}")

        # Positive controls on probe_sym_hits: prove the SAME ptrace tool detects opt & ld & glibc when actually invoked!
        for label, binp in [("C1", C1_BIN), ("C2", C2_BIN)]:
            out_po = os.path.join(td, f"ps_pos_opt_{label}.o")
            prc, crc, ec, hits, _, _ = run_probe_syms(binp, ["wf_cc_run_opt_inproc_cold", "wf_opt_init_cold"],
                                                      ["cc", "--wf-opt", "-O2", "-c", MODE_PROBE_C, "-o", out_po])
            ok_pos = (prc == 0 and crc == 0 and ec == 1 and hits.get("wf_cc_run_opt_inproc_cold", 0) >= 1 and hits.get("wf_opt_init_cold", 0) >= 1)
            overall_ok = overall_ok and ok_pos
            pl(f"  [POS {label} cc --wf-opt -O2]     rc={crc} execve={ec} hits={hits} -> {'PASS' if ok_pos else 'FAIL'}")

        out_pld = os.path.join(td, "ps_pos_ld_out")
        prc, crc, ec, hits, _, _ = run_probe_syms(C2_BIN, ["wf_cc_run_ld_inproc_cold", "wf_cc_start_glibc", "buster_ld_inproc_main", "run_foreign_link"],
                                                  ["ld", "-static", "-e", "_start", o_start, o_helper, "-o", out_pld])
        ok_pld = (prc == 0 and crc == 0 and ec == 1 and
                  hits.get("wf_cc_run_ld_inproc_cold", 0) == 1 and hits.get("wf_cc_start_glibc", 0) == 1 and
                  hits.get("buster_ld_inproc_main", 0) == 1 and hits.get("run_foreign_link", 0) == 1)
        overall_ok = overall_ok and ok_pld
        pl(f"  [POS C2 ld smoke link]        rc={crc} execve={ec} hits={hits} -> {'PASS' if ok_pld else 'FAIL'}")

        # =========================================================================
        # 4. DELIBERATE ERROR PATHS & STALE OBJECT CLEANUP
        # =========================================================================
        pl("\n## 4. Deliberate Error Paths & Clean Object State")
        bad_c = os.path.join(td, "syntax_err.c")
        open(bad_c, "w").write("int broken( { ;\n")
        for label, binp in [("C1", C1_BIN), ("C2", C2_BIN)]:
            # 4a. Missing subcommand / wrong subcommand / bare -c without "cc"
            for ename, argv in [
                ("no_args", []),
                ("bad_subcmd", ["bogus"]),
                ("missing_cc_prefix", ["-c", tiny_c, "-o", os.path.join(td, f"err_noprefix_{label}.o")]),
            ]:
                p = subprocess.run([binp] + argv, capture_output=True, text=True)
                no_file = not os.path.exists(os.path.join(td, f"err_noprefix_{label}.o"))
                ok_e = (p.returncode == 1 and len(p.stderr.strip()) > 0 and no_file)
                overall_ok = overall_ok and ok_e
                pl(f"  [{label} {ename:18s}] rc={p.returncode} stderr={p.stderr.strip()!r} no_stray_obj={no_file} -> {'PASS' if ok_e else 'FAIL'}")

            # 4b. Pre-seeded stale output file must be removed on compile error & missing source
            for ename, src_arg in [("syntax_err", bad_c), ("missing_src", os.path.join(td, "no_such_file.c"))]:
                stale_o = os.path.join(td, f"stale_{label}_{ename}.o")
                open(stale_o, "wb").write(b"STALE_OBJECT_SENTINEL")
                p = subprocess.run([binp, "cc", "-c", src_arg, "-o", stale_o], capture_output=True, text=True)
                removed = not os.path.exists(stale_o)
                ok_e = (p.returncode != 0 and removed and len(p.stderr.strip()) > 0)
                overall_ok = overall_ok and ok_e
                pl(f"  [{label} cc {ename:12s}] rc={p.returncode} stale_removed={removed} stderr_first={p.stderr.splitlines()[0]!r} -> {'PASS' if ok_e else 'FAIL'}")

        # =========================================================================
        # 5. ELF SECTIONS, PT_LOAD SEGMENTS, 4 KiB PAGES, SYMBOLS & SHA-256 AUDIT
        # =========================================================================
        pl("\n## 5. ELF Sections, PT_LOAD Segments, 4 KiB Page Counts, Hot Symbols & SHA-256 Audit")
        HOT_OPT = [
            "wf_eval_expr_base", "wf_lower_function_body_base", "wf_lex_tile_core",
            "wf_pp_expand_raw_to_tile", "wf_encode_flush", "wf_handle_directive",
            "wf_warp_inactive_if", "wf_sink_walk_expr", "wf_sink_walk_body", "wf_opt_ssa_finalize",
        ]
        HOT_CC = [
            "wf_eval_expr", "wf_lower_function_body_fast", "wf_lex_tile_core",
            "wf_pp_expand_raw_to_tile", "wf_encode_flush", "wf_handle_directive", "wf_warp_inactive_if",
        ]
        HOT_LD = [
            "foreign_link_relocations_range_checked", "executable_patch_range",
            "executable_count", "executable_chunks",
            "foreign_resolve_records", "foreign_parse",
            "executable_debug_apply_cursor", "foreign_debug_strings_merge_1t",
        ]
        elf_detail_lines = []
        for label, binp in [
            ("A6_committed", A6_COMM),
            ("A6_fresh",     A6_FRESH),
            ("C0_A4R",       C0_BIN),
            ("C1",           C1_BIN),
            ("C2",           C2_BIN),
        ]:
            loads, secs, syms, ph, sh = parse_elf_audit(binp)
            fsize = os.path.getsize(binp)
            tot_file_pages = sum(math.ceil(fsz / 4096) for (_, _, fsz, _, _, _) in loads)
            tot_mem_pages = sum(math.ceil(msz / 4096) for (_, _, _, msz, _, _) in loads)
            opt_present = sum(1 for s in HOT_OPT if s in syms)
            cc_present = sum(1 for s in HOT_CC if s in syms)
            ld_present = sum(1 for s in HOT_LD if s in syms)
            txt_sz = secs.get(".text", (0, 0, 0))[2]
            ro_sz = secs.get(".rodata", (0, 0, 0))[2]
            data_sz = secs.get(".data", (0, 0, 0))[2]
            bss_sz = secs.get(".bss", (0, 0, 0))[2]
            pl(f"  {label:13s}: file={fsize:8d} B  PT_LOAD={len(loads)}  file_4K_pages={tot_file_pages:5d}  mem_4K_pages={tot_mem_pages:6d}  syms={len(syms):5d}  hot_cc={cc_present}/7  hot_opt={opt_present:2d}/10  hot_ld={ld_present}/8")
            pl(f"                 .text={txt_sz:7d} B  .rodata={ro_sz:7d} B  .data={data_sz:6d} B  .bss={bss_sz:9d} B  sha256={sha256(binp)}")
            for idx, (off, va, fsz, msz, flg, align) in enumerate(loads):
                pl(f"                 LOAD[{idx}] flg={flg:4s} off=0x{off:06x} va=0x{va:08x} filesz=0x{fsz:06x} ({math.ceil(fsz/4096):4d}p) memsz=0x{msz:08x} ({math.ceil(msz/4096):5d}p) align=0x{align:x}")
            elf_detail_lines.append(f"=== {label} ({binp}) ===\n--- Program Headers ---\n{ph}\n--- Section Headers ---\n{sh}\n")
            if label == "C2":
                overall_ok = overall_ok and (opt_present == 10 and ld_present == 8)
            elif label in ("C0_A4R", "C1"):
                overall_ok = overall_ok and (opt_present == 10 and ld_present == 0)

        open(os.path.join(TC, "probes/elf-headers-full.txt"), "w").write("\n".join(elf_detail_lines))

        # =========================================================================
        # 6. ZERO-COPY STACK-FRAME PROOF (v2 vs legacy v1) & ISA TIER GUARD (--host-tier=v3)
        # =========================================================================
        pl("\n## 6. Zero-Copy Stack-Frame Disassembly Proof (v2 vs legacy-v1) & ISA Host-Tier Guard")
        def wf_cc_main_sub_rsp(binp):
            out = subprocess.check_output(["objdump", "-d", binp], text=True)
            in_fn = False
            subs = []
            for ln in out.splitlines():
                if "<wf_cc_main>:" in ln:
                    in_fn = True
                    continue
                if in_fn:
                    if re.match(r"^[0-9a-f]+ <", ln):
                        break
                    if "sub" in ln and "%rsp" in ln:
                        subs.append(ln.strip())
                    if len(subs) >= 3:
                        break
            return subs

        for label, binp in [
            ("C0_A4R", C0_BIN),
            ("C1_v1_legacy", os.path.join(TC, "legacy-v1-stack-copy/bins/c1-v1/buster")),
            ("C1_v2_zerocopy", C1_BIN),
            ("C2_v1_legacy", os.path.join(TC, "legacy-v1-stack-copy/bins/c2-v1/buster")),
            ("C2_v2_zerocopy", C2_BIN),
        ]:
            if os.path.exists(binp):
                subs = wf_cc_main_sub_rsp(binp)
                pl(f"  {label:16s} wf_cc_main stack alloc: {subs}")
        # Verify v2 C1/C2 have NO >=0x800 (2048 B) stack subtraction!
        for label, binp in [("C1_v2", C1_BIN), ("C2_v2", C2_BIN)]:
            subs = wf_cc_main_sub_rsp(binp)
            has_big = any(re.search(r"\$0x[89a-f][0-9a-f]{2},%rsp|\$0x[1-9a-f][0-9a-f]{3,},%rsp", s) for s in subs)
            overall_ok = overall_ok and (not has_big)
            pl(f"  [{label} zero-copy stack check] big_stack_sub_ge_2048B={has_big} -> {'PASS' if not has_big else 'FAIL'}")

        # ISA host-tier refusal check (--host-tier=v3 must refuse cleanly with exit 1, no SIGILL!)
        for label, binp in [("C1_v2", C1_BIN), ("C2_v2", C2_BIN)]:
            p_isa = subprocess.run([binp, "--host-tier=v3", "cc", "-c", tiny_c, "-o", os.path.join(td, f"isa_{label}.o")],
                                   capture_output=True, text=True)
            ok_isa = (p_isa.returncode == 1 and len(p_isa.stderr.strip()) > 0 and not os.path.exists(os.path.join(td, f"isa_{label}.o")))
            overall_ok = overall_ok and ok_isa
            pl(f"  [{label} ISA guard --host-tier=v3] rc={p_isa.returncode} stderr={p_isa.stderr.strip()!r} -> {'PASS' if ok_isa else 'FAIL'}")

    pl(f"\n=== TRIAL C FUNCTIONAL & REACHABILITY PROBES OVERALL: {'PASS' if overall_ok else 'FAIL'} ===")
    open(os.path.join(TC, "probes/trial-c-functional-and-elf-probes.txt"), "w").write("\n".join(lines) + "\n")
    sys.exit(0 if overall_ok else 1)

if __name__ == "__main__":
    main()
