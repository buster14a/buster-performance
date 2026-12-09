#!/usr/bin/env python3
import argparse
import hashlib
import json
import os
import shutil
import statistics
import subprocess
import sys
import time

D = os.path.expanduser("~/buster-fast-bench/4273-antigravity")
COMPILER_BASE = os.path.join(D, "bin", "compiler-base")
BUSTER_LD = os.path.join(D, "bin", "buster-ld-wave6")
BUSTER_LDC = os.path.join(D, "bin", "buster-ldc-wave6")
MUTATE_PY = os.path.join(D, "scripts", "mutate_obj.py")
READELF = "/usr/bin/readelf"
DWARFDUMP = "/usr/bin/llvm-dwarfdump"


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while True:
            b = f.read(1 << 20)
            if not b:
                break
            h.update(b)
    return h.hexdigest()


def load_list_row(list_path, key):
    with open(list_path) as f:
        for line in f:
            parts = line.rstrip("\n").split("\t")
            if parts and parts[0] == key:
                return parts[1], parts[2], parts[3:]
    return None


def bump_mtime(path, min_delta_ns=20_000_000):
    st = os.stat(path)
    now_ns = time.time_ns()
    target_ns = max(now_ns, st.st_mtime_ns + min_delta_ns)
    os.utime(path, ns=(target_ns, target_ns))


def run_cmd(cmd, cwd, pin, env=None):
    orig_aff = None
    if pin != "all":
        orig_aff = os.sched_getaffinity(0)
        os.sched_setaffinity(0, {int(c) for c in pin.split(",")})
    try:
        t0 = time.monotonic_ns()
        res = subprocess.run(cmd, cwd=cwd, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
        dt_us = (time.monotonic_ns() - t0) / 1000.0
    finally:
        if orig_aff is not None:
            os.sched_setaffinity(0, orig_aff)
    return dt_us, res


def rewrite_buster_args(raw_args, new_out, new_obj):
    out = []
    orig_obj = None
    i = 0
    while i < len(raw_args):
        a = raw_args[i]
        if a == "-o" and i + 1 < len(raw_args):
            out.extend(["-o", new_out])
            i += 2
            continue
        if orig_obj is None and a.endswith(".o") and not os.path.basename(a).startswith(("crt", "Scrt")):
            orig_obj = a
            out.append(new_obj)
            i += 1
            continue
        out.append(a)
        i += 1
    assert orig_obj is not None
    return out, orig_obj


def rewrite_bald_args(raw_args, new_out, new_obj, cache_path):
    out = []
    orig_obj = None
    i = 0
    while i < len(raw_args):
        a = raw_args[i]
        if a == "--no-incremental":
            out.append("--incremental")
            i += 1
            continue
        if a.startswith("--cache="):
            out.append(f"--cache={cache_path}")
            i += 1
            continue
        if a == "-o" and i + 1 < len(raw_args):
            out.extend(["-o", new_out])
            i += 2
            continue
        if orig_obj is None and a.endswith(".o") and not os.path.basename(a).startswith(("crt", "Scrt")):
            orig_obj = a
            out.append(new_obj)
            i += 1
            continue
        out.append(a)
        i += 1
    assert orig_obj is not None
    return out, orig_obj


def bench_mode(inp, mode, warmups, rounds, seed_rounds, results_dir):
    list_path = os.path.join(D, "lists", "wave6", f"{inp}.{mode}.list")
    suf = "_1t" if mode == "1t" else ""
    pin, cwd, bld_full = load_list_row(list_path, f"buster_ld{suf}")
    _, _, base_full = load_list_row(list_path, f"base{suf}")
    _, _, bald_full = load_list_row(list_path, f"bald{suf}")

    wdir = f"/dev/shm/4273-antigravity/bench-w6/{inp}.{mode}"
    shutil.rmtree(wdir, ignore_errors=True)
    os.makedirs(wdir, exist_ok=True)
    sock = os.path.join(wdir, "ld.sock")

    orig_copy = os.path.join(wdir, "orig.o")
    edit_exact = os.path.join(wdir, "edit_exact.o")
    edit_grow = os.path.join(wdir, "edit_grow.o")
    work_o = os.path.join(wdir, "work.o")

    ld_out = os.path.join(wdir, "ld.out")
    ld_inc_out = os.path.join(wdir, "ld_inc.out")
    sock_out = os.path.join(wdir, "sock.out")
    bald_out = os.path.join(wdir, "bald.out")
    base_verify_out = os.path.join(wdir, "base_verify.out")
    bald_cache = os.path.join(wdir, "bald.cache")

    ld_args, orig_obj = rewrite_buster_args(bld_full[1:], ld_out, work_o)
    ld_inc_args = ["--incremental"] + [ld_inc_out if x == ld_out else x for x in ld_args]
    sock_args = [sock_out if x == ld_out else x for x in ld_args]
    base_args, _ = rewrite_buster_args(base_full[2:], base_verify_out, work_o)
    if "--build-id" not in base_full:
        ld_args = [x for x in ld_args if x != "--build-id"]
        ld_inc_args = [x for x in ld_inc_args if x != "--build-id"]
        sock_args = [x for x in sock_args if x != "--build-id"]
    bald_args, _ = rewrite_bald_args(bald_full[1:], bald_out, work_o, bald_cache)
    bald_bin = bald_full[0]

    shutil.copy2(orig_obj, orig_copy)
    shutil.copy2(orig_copy, work_o)

    subprocess.run(["python3", MUTATE_PY, orig_copy, edit_exact], check=True, stdout=subprocess.DEVNULL)
    subprocess.run(["python3", MUTATE_PY, "--grow", "16", orig_copy, edit_grow], check=True, stdout=subprocess.DEVNULL)

    # Pre-verify edit_grow.o links cleanly with cold compiler-base.
    shutil.copy2(edit_grow, work_o)
    _, r = run_cmd([COMPILER_BASE, "link-foreign"] + base_args, cwd, pin)
    if r.returncode != 0:
        raise RuntimeError(f"edit_grow.o failed cold compiler-base on {inp}.{mode}: {r.stderr}")
    os.unlink(base_verify_out)

    # Precompute cold compiler-base sha256 for edit_exact.o so edit1-exact asserts identity.
    shutil.copy2(edit_exact, work_o)
    _, r = run_cmd([COMPILER_BASE, "link-foreign"] + base_args, cwd, pin)
    if r.returncode != 0:
        raise RuntimeError(f"edit_exact.o failed cold compiler-base on {inp}.{mode}: {r.stderr}")
    expected_edit_sha = sha256_file(base_verify_out)
    os.unlink(base_verify_out)

    shutil.copy2(orig_copy, work_o)
    bump_mtime(work_o)

    rows = []
    summary = {"workload": inp, "mode": mode, "metrics": {}}
    daemon_log = os.path.join(wdir, "daemon.log")
    daemon_proc = None

    def record(tool, scenario, samples_us, note="ok"):
        med_ms = statistics.median(samples_us) / 1000.0 if samples_us else None
        summary["metrics"][f"{tool}:{scenario}"] = {
            "median_ms": med_ms,
            "n": len(samples_us),
            "status": note,
        }
        for idx, us in enumerate(samples_us):
            rows.append(f"{inp}\t{mode}\t{tool}\t{scenario}\t{idx}\t{us:.1f}\t{note}\n")

    try:
        daemon_lanes = "1" if mode == "1t" else "8"
        with open(daemon_log, "w") as lf:
            daemon_proc = subprocess.Popen(
                [BUSTER_LD, "--daemon", "--socket", sock, "--lanes", daemon_lanes],
                stdout=lf,
                stderr=subprocess.STDOUT,
            )
        ok = False
        for _ in range(100):
            if os.path.exists(sock):
                pr = subprocess.run([BUSTER_LD, "--ping", "--socket", sock], capture_output=True)
                if pr.returncode == 0:
                    ok = True
                    break
            time.sleep(0.05)
        if not ok:
            raise RuntimeError("daemon --ping timeout")

        # 1. buster-ldc seed (distinct -o per iteration so each is a genuine miss)
        seed_samples = []
        for idx in range(seed_rounds + 1):
            sout = os.path.join(wdir, f"seed_{idx}.out")
            sargs = [sout if x == ld_out else x for x in ld_args]
            dt_us, sr = run_cmd([BUSTER_LDC, "--socket", sock] + sargs, cwd, pin)
            if sr.returncode != 0:
                raise RuntimeError(f"buster-ldc seed failed {inp}.{mode}: {sr.stderr}")
            if os.path.exists(sout):
                os.unlink(sout)
            if idx > 0:
                seed_samples.append(dt_us)
        record("buster_ldc", "seed", seed_samples)

        # Ensure main ld_out is seeded before warm0 / touch1 / edit1-exact
        shutil.copy2(orig_copy, work_o)
        bump_mtime(work_o)
        _, sr0 = run_cmd([BUSTER_LDC, "--socket", sock] + ld_args, cwd, pin)
        if sr0.returncode != 0:
            raise RuntimeError(f"buster-ldc initial seed failed {inp}.{mode}: {sr0.stderr}")

        # 2. buster-ldc warm0
        s_warm = []
        for i in range(warmups + rounds):
            dt_us, rr = run_cmd([BUSTER_LDC, "--socket", sock] + ld_args, cwd, pin)
            if rr.returncode != 0:
                raise RuntimeError(f"buster-ldc warm0 fail: {rr.stderr}")
            if i >= warmups:
                s_warm.append(dt_us)
        record("buster_ldc", "warm0", s_warm)

        # 3. buster-ldc touch1
        s_touch = []
        for i in range(warmups + rounds):
            bump_mtime(work_o)
            dt_us, rr = run_cmd([BUSTER_LDC, "--socket", sock] + ld_args, cwd, pin)
            if rr.returncode != 0:
                raise RuntimeError(f"buster-ldc touch1 fail: {rr.stderr}")
            if i >= warmups:
                s_touch.append(dt_us)
        record("buster_ldc", "touch1", s_touch)

        # 4. buster-ldc edit1-exact (verify sha256 == expected_edit_sha on edit_exact.o!)
        s_edit = []
        for i in range(warmups + rounds):
            use_edit = (i % 2 == 0)
            shutil.copy2(edit_exact if use_edit else orig_copy, work_o)
            bump_mtime(work_o)
            dt_us, rr = run_cmd([BUSTER_LDC, "--socket", sock] + ld_args, cwd, pin)
            if rr.returncode != 0:
                raise RuntimeError(f"buster-ldc edit1-exact fail: {rr.stderr}")
            if i == 0:
                got_sha = sha256_file(ld_out)
                if got_sha != expected_edit_sha:
                    raise RuntimeError(f"edit1-exact sha mismatch {inp}.{mode}: {got_sha} != {expected_edit_sha}")
            if i >= warmups:
                s_edit.append(dt_us)
        record("buster_ldc", "edit1_exact", s_edit)

        # 5. buster-ldc edit1-grow --incremental
        shutil.copy2(orig_copy, work_o)
        bump_mtime(work_o)
        _, ig0 = run_cmd([BUSTER_LDC, "--socket", sock] + ld_inc_args, cwd, pin)
        if ig0.returncode != 0:
            raise RuntimeError(f"buster-ldc inc seed fail: {ig0.stderr}")
        s_grow = []
        for i in range(warmups + rounds):
            use_grow = (i % 2 == 0)
            shutil.copy2(edit_grow if use_grow else orig_copy, work_o)
            bump_mtime(work_o)
            dt_us, rr = run_cmd([BUSTER_LDC, "--socket", sock] + ld_inc_args, cwd, pin)
            if rr.returncode != 0:
                raise RuntimeError(f"buster-ldc edit1-grow fail: {rr.stderr}")
            if i == 0:
                r1 = subprocess.run([READELF, "-WS", ld_inc_out], capture_output=True, text=True)
                if r1.returncode != 0:
                    raise RuntimeError(f"readelf -WS failed on {inp}.{mode}: {r1.stderr}")
                if inp in ("sqlite_g", "raddbg", "synth_g", "buster_self"):
                    r2 = subprocess.run([DWARFDUMP, "--verify", ld_inc_out], capture_output=True, text=True)
                    if r2.returncode != 0:
                        raise RuntimeError(f"llvm-dwarfdump --verify failed on {inp}.{mode}: {r2.stdout}\n{r2.stderr}")
                elif inp == "synthcpp_g":
                    import re
                    r2 = subprocess.run([DWARFDUMP, "--verify", ld_inc_out], capture_output=True, text=True)
                    tail_txt = "\n".join((r2.stdout + "\n" + r2.stderr).splitlines()[-20:])
                    counts = {m.group(1): int(m.group(2)) for m in re.finditer(r"error:\s+(.+?)\s+occurred\s+(\d+)\s+time\(s\)\.", tail_txt)}
                    expected_counts = {
                        "DIE address ranges are not contained by parent ranges": 766578,
                        "DIE has overlapping DW_AT_ranges": 87823,
                        "DIEs have overlapping address ranges": 1202841,
                    }
                    if counts != expected_counts:
                        raise RuntimeError(f"synthcpp_g dwarfdump counts drifted: {counts} vs {expected_counts}\n{tail_txt}")
            if i >= warmups:
                s_grow.append(dt_us)
        record("buster_ldc", "edit1_grow", s_grow)

        # 6. buster-ld --socket: warm0, touch1, edit1-exact
        shutil.copy2(orig_copy, work_o)
        bump_mtime(work_o)
        _, sk0 = run_cmd([BUSTER_LD, "--socket", sock] + sock_args, cwd, pin)
        if sk0.returncode != 0:
            raise RuntimeError(f"buster-ld --socket seed fail: {sk0.stderr}")
        sw, st, se = [], [], []
        for i in range(warmups + rounds):
            dt_us, rr = run_cmd([BUSTER_LD, "--socket", sock] + sock_args, cwd, pin)
            if rr.returncode != 0:
                raise RuntimeError(f"buster-ld --socket warm0 fail: {rr.stderr}")
            if i >= warmups:
                sw.append(dt_us)
        for i in range(warmups + rounds):
            bump_mtime(work_o)
            dt_us, rr = run_cmd([BUSTER_LD, "--socket", sock] + sock_args, cwd, pin)
            if rr.returncode != 0:
                raise RuntimeError(f"buster-ld --socket touch1 fail: {rr.stderr}")
            if i >= warmups:
                st.append(dt_us)
        for i in range(warmups + rounds):
            use_edit = (i % 2 == 0)
            shutil.copy2(edit_exact if use_edit else orig_copy, work_o)
            bump_mtime(work_o)
            dt_us, rr = run_cmd([BUSTER_LD, "--socket", sock] + sock_args, cwd, pin)
            if rr.returncode != 0:
                raise RuntimeError(f"buster-ld --socket edit1-exact fail: {rr.stderr}")
            if i >= warmups:
                se.append(dt_us)
        record("buster_ld_sock", "warm0", sw)
        record("buster_ld_sock", "touch1", st)
        record("buster_ld_sock", "edit1_exact", se)

        # Stop daemon cleanly before bald --incremental tests
        subprocess.run([BUSTER_LD, "--stop", "--socket", sock], capture_output=True, timeout=5)
        daemon_proc.wait(timeout=5)
        daemon_proc = None

        # 7. bald --incremental
        shutil.copy2(orig_copy, work_o)
        bump_mtime(work_o)
        _, bseed = run_cmd([bald_bin] + bald_args, cwd, pin)
        if bseed.returncode != 0:
            msg = f"fail:rc={bseed.returncode}:{(bseed.stderr or '').splitlines()[:1]}"
            for sc in ("warm0", "touch1", "edit1_exact", "edit1_grow"):
                record("bald_inc", sc, [], note=msg)
        else:
            for sc, mut_kind in [
                ("warm0", None),
                ("touch1", "touch"),
                ("edit1_exact", "exact"),
                ("edit1_grow", "grow"),
            ]:
                if sc == "edit1_grow":
                    shutil.copy2(orig_copy, work_o)
                    bump_mtime(work_o)
                    run_cmd([bald_bin] + bald_args, cwd, pin)
                bs = []
                failed_note = None
                for i in range(warmups + rounds):
                    if mut_kind == "touch":
                        bump_mtime(work_o)
                    elif mut_kind == "exact":
                        shutil.copy2(edit_exact if (i % 2 == 0) else orig_copy, work_o)
                        bump_mtime(work_o)
                    elif mut_kind == "grow":
                        shutil.copy2(edit_grow if (i % 2 == 0) else orig_copy, work_o)
                        bump_mtime(work_o)
                    dt_us, br = run_cmd([bald_bin] + bald_args, cwd, pin)
                    if br.returncode != 0:
                        failed_note = f"fail:rc={br.returncode}"
                        break
                    if i >= warmups:
                        bs.append(dt_us)
                if failed_note:
                    record("bald_inc", sc, [], note=failed_note)
                else:
                    record("bald_inc", sc, bs)

        os.makedirs(results_dir, exist_ok=True)
        with open(os.path.join(results_dir, f"{inp}.{mode}.tsv"), "w") as f:
            f.write("workload\tmode\ttool\tscenario\tround\twall_us\tstatus\n")
            f.writelines(rows)
        with open(os.path.join(results_dir, f"{inp}.{mode}.json"), "w") as f:
            json.dump(summary, f, indent=2)
            f.write("\n")

        # Concise status print
        m = summary["metrics"]
        def fmt(k):
            v = m.get(k, {})
            return f"{v['median_ms']:.3f}ms" if v.get("median_ms") is not None else v.get("status", "n/a")
        print(
            f"{inp}.{mode}: seed={fmt('buster_ldc:seed')} warm0={fmt('buster_ldc:warm0')} "
            f"touch1={fmt('buster_ldc:touch1')} exact={fmt('buster_ldc:edit1_exact')} "
            f"grow={fmt('buster_ldc:edit1_grow')} sock_exact={fmt('buster_ld_sock:edit1_exact')} "
            f"bald_inc_exact={fmt('bald_inc:edit1_exact')} bald_inc_grow={fmt('bald_inc:edit1_grow')}"
        )
    finally:
        if daemon_proc is not None and daemon_proc.poll() is None:
            try:
                subprocess.run([BUSTER_LD, "--stop", "--socket", sock], capture_output=True, timeout=5)
                daemon_proc.wait(timeout=3)
            except Exception:
                daemon_proc.kill()
                daemon_proc.wait()
        shutil.rmtree(wdir, ignore_errors=True)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--workload", required=True)
    p.add_argument("--modes", default="1t,mt")
    p.add_argument("--warmups", type=int, default=3)
    p.add_argument("--rounds", type=int, default=15)
    p.add_argument("--seed-rounds", type=int, default=5)
    p.add_argument("--results-dir", default=os.path.join(D, "results", "wave6-daemon"))
    args = p.parse_args()
    for mode in args.modes.split(","):
        bench_mode(args.workload, mode.strip(), args.warmups, args.rounds, args.seed_rounds, args.results_dir)


if __name__ == "__main__":
    main()
