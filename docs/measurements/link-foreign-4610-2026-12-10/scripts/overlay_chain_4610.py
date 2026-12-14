#!/usr/bin/env python3
import hashlib
import os
import re
import shutil
import subprocess
import time

D_4610 = os.path.expanduser("~/buster-fast-bench/4610-antigravity")
LISTS_DIR = os.path.expanduser("~/buster-fast-bench/4273-antigravity/lists/wave6")
BLD = os.path.join(D_4610, "bin", "buster-ld-cur")
LDC = os.path.join(D_4610, "bin", "buster-ldc-cur")
COMPILER_BASE = os.path.join(D_4610, "bin", "compiler-base")
MUTATE_PY = os.path.join(D_4610, "scripts", "mutate_obj.py")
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


def bump_mtime(path, min_delta_ns=20_000_000):
    st = os.stat(path)
    now_ns = time.time_ns()
    target_ns = max(now_ns, st.st_mtime_ns + min_delta_ns)
    os.utime(path, ns=(target_ns, target_ns))


def load_list_row(workload, key):
    path = os.path.join(LISTS_DIR, f"{workload}.mt.list")
    with open(path) as f:
        for line in f:
            parts = line.rstrip("\n").split("\t")
            if parts and parts[0] == key:
                return parts[1], parts[2], parts[3:]
    raise RuntimeError(f"missing {key} in {path}")


def rewrite_args(raw_args, new_out, new_obj):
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


def parse_sec_bounds(elf_path):
    res = subprocess.run([READELF, "-SW", elf_path], capture_output=True, text=True, check=True)
    bounds = {}
    for line in res.stdout.splitlines():
        m = re.search(r"\[\s*\d+\]\s+(\S+)\s+\S+\s+[0-9a-fA-F]+\s+([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s", line)
        if m:
            name = m.group(1)
            off = int(m.group(2), 16)
            sz = int(m.group(3), 16)
            bounds[name] = (off, off + sz)
    return bounds


def verify_output(inp, out_path):
    r1 = subprocess.run([READELF, "-WS", out_path], capture_output=True, text=True)
    if r1.returncode != 0:
        raise RuntimeError(f"readelf -WS failed on {inp}: {r1.stderr}")
    r2 = subprocess.run([DWARFDUMP, "--verify", out_path], capture_output=True, text=True)
    if inp == "synthcpp_g":
        tail_txt = "\n".join((r2.stdout + "\n" + r2.stderr).splitlines()[-20:])
        counts = {m.group(1): int(m.group(2)) for m in re.finditer(r"error:\s+(.+?)\s+occurred\s+(\d+)\s+time\(s\)\.", tail_txt)}
        expected_counts = {
            "DIE address ranges are not contained by parent ranges": 766578,
            "DIE has overlapping DW_AT_ranges": 87823,
            "DIEs have overlapping address ranges": 1202841,
        }
        if counts != expected_counts:
            raise RuntimeError(f"synthcpp_g dwarfdump counts drifted: {counts} vs {expected_counts}\n{tail_txt}")
    else:
        if r2.returncode != 0:
            raise RuntimeError(f"llvm-dwarfdump --verify failed on {inp}: {r2.stdout}\n{r2.stderr}")


def run_chain_for(inp):
    print(f"=== Multi-edit overlay chain: {inp} ===", flush=True)
    wdir = f"/dev/shm/4610-antigravity/overlay-chain-{inp}"
    shutil.rmtree(wdir, ignore_errors=True)
    os.makedirs(wdir, exist_ok=True)
    sock = os.path.join(wdir, "ld.sock")
    daemon_log = os.path.join(wdir, "daemon.log")
    daemon_proc = None

    def cleanup():
        nonlocal daemon_proc
        try:
            subprocess.run([BLD, "--stop", "--socket", sock], capture_output=True, timeout=5)
        except Exception:
            pass
        if daemon_proc is not None and daemon_proc.poll() is None:
            try:
                daemon_proc.wait(timeout=3)
            except Exception:
                daemon_proc.kill()
                daemon_proc.wait()
        shutil.rmtree(wdir, ignore_errors=True)

    try:
        with open(daemon_log, "w") as lf:
            daemon_proc = subprocess.Popen(
                [BLD, "--daemon", "--socket", sock, "--lanes", "8"],
                stdout=lf,
                stderr=subprocess.STDOUT,
            )
        ping_ok = False
        for _ in range(100):
            if os.path.exists(sock):
                if subprocess.run([BLD, "--ping", "--socket", sock], capture_output=True).returncode == 0:
                    ping_ok = True
                    break
            time.sleep(0.05)
        assert ping_ok, f"daemon failed to start for {inp}"

        _, cwd, bld_full = load_list_row(inp, "buster_ld")
        _, _, base_full = load_list_row(inp, "base")

        out_path = os.path.join(wdir, "out.inc")
        cold_path = os.path.join(wdir, "out.cold")
        seed_save = os.path.join(wdir, "out.seed")
        work_o = os.path.join(wdir, "work.o")
        orig_o = os.path.join(wdir, "orig.o")
        exact1_o = os.path.join(wdir, "exact1.o")
        grow1_o = os.path.join(wdir, "grow1.o")
        grow2_o = os.path.join(wdir, "grow2.o")
        shrink_o = os.path.join(wdir, "shrink.o")
        exact_ov_o = os.path.join(wdir, "exact_ov.o")

        ld_args, orig_obj = rewrite_args(bld_full[1:], out_path, work_o)
        base_args, _ = rewrite_args(base_full[2:], cold_path, work_o)
        if "--build-id" not in base_full:
            ld_args = [x for x in ld_args if x != "--build-id"]
        inc_ld_args = ["--incremental"] + ld_args
        inc_base_args = ["--incremental"] + base_args

        shutil.copy2(orig_obj, orig_o)
        subprocess.run(["python3", MUTATE_PY, orig_o, exact1_o], check=True, stdout=subprocess.DEVNULL)
        subprocess.run(["python3", MUTATE_PY, "--grow", "16", orig_o, grow1_o], check=True, stdout=subprocess.DEVNULL)
        subprocess.run(["python3", MUTATE_PY, "--grow", "32", orig_o, grow2_o], check=True, stdout=subprocess.DEVNULL)
        subprocess.run(["python3", MUTATE_PY, "--grow", "8", orig_o, shrink_o], check=True, stdout=subprocess.DEVNULL)
        subprocess.run(["python3", MUTATE_PY, shrink_o, exact_ov_o], check=True, stdout=subprocess.DEVNULL)

        def step(name, src_obj, touch=False):
            if src_obj is not None:
                shutil.copy2(src_obj, work_o)
            if touch or src_obj is not None:
                bump_mtime(work_o)
            t0 = time.monotonic_ns()
            r = subprocess.run([LDC, "--socket", sock] + inc_ld_args, cwd=cwd, capture_output=True, text=True)
            dt_ms = (time.monotonic_ns() - t0) / 1e6
            if r.returncode != 0:
                raise RuntimeError(f"{inp}.{name} failed rc={r.returncode}: {r.stderr}")
            verify_output(inp, out_path)
            sha = sha256_file(out_path)
            print(f"  [PASS] {inp}.{name:14s} {dt_ms:7.3f} ms  sha={sha[:16]}", flush=True)
            return sha

        def cold_sha(src_obj):
            shutil.copy2(src_obj, work_o)
            r = subprocess.run([COMPILER_BASE, "link-foreign"] + inc_base_args, cwd=cwd, capture_output=True, text=True)
            if r.returncode != 0:
                raise RuntimeError(f"cold compiler-base failed {inp}: {r.stderr}")
            return sha256_file(cold_path)

        cold_orig = cold_sha(orig_o)
        cold_exact1 = cold_sha(exact1_o)

        s_seed = step("seed", orig_o)
        assert s_seed == cold_orig, f"{inp}.seed != cold_orig: {s_seed} != {cold_orig}"
        shutil.copy2(out_path, seed_save)

        s_touch1 = step("touch1", None, touch=True)
        assert s_touch1 == cold_orig, f"{inp}.touch1 != cold_orig"

        s_exact1 = step("exact1", exact1_o)
        assert s_exact1 == cold_exact1, f"{inp}.exact1 != cold_exact1"

        s_grow1 = step("grow1(+16)", grow1_o)
        s_touch_ov = step("touch_overlay", None, touch=True)
        assert s_touch_ov == s_grow1, f"{inp}.touch_overlay != grow1"

        step("grow2(+32)", grow2_o)
        step("shrink(+8)", shrink_o)
        step("exact_overlay", exact_ov_o)
        step("back_to_orig", orig_o)

        with open(seed_save, "rb") as f1, open(out_path, "rb") as f2:
            b1, b2 = f1.read(), f2.read()
        assert len(b1) == len(b2), f"{inp}.back_to_orig size {len(b2)} != seed size {len(b1)}"
        diffs = [i for i in range(len(b1)) if b1[i] != b2[i]]
        sec_bounds = parse_sec_bounds(seed_save)
        bid_lo, bid_hi = sec_bounds.get(".note.gnu.build-id", (0, 0))
        txt_lo, txt_hi = sec_bounds[".text"]
        txt_slot_hi = min([lo for _, (lo, _) in sec_bounds.items() if lo > txt_lo] + [len(b1)])
        bad = []
        tail_vals_new = set()
        tail_vals_old = set()
        for off in diffs:
            if bid_lo <= off < bid_hi:
                continue
            if txt_lo <= off < txt_slot_hi and ((b1[off] == 0xCC and b2[off] == 0x00) or (b2[off] == 0xCC and b1[off] == 0x00)):
                tail_vals_old.add(b1[off])
                tail_vals_new.add(b2[off])
                continue
            bad.append(off)
        assert not bad, (
            f"{inp}.back_to_orig unexpected diffs at offsets {bad[:20]} (total {len(bad)}) "
            f"txt=({hex(txt_lo)}, {hex(txt_hi)}, slot_hi={hex(txt_slot_hi)}) "
            f"new={[b2[x] for x in bad[:8]]} old={[b1[x] for x in bad[:8]]}"
        )
        # Group contiguous diff ranges for clear log
        ranges = []
        for off in diffs:
            if not ranges or off != ranges[-1][1] + 1:
                ranges.append([off, off])
            else:
                ranges[-1][1] = off
        rstr = tuple(hex(x) for pair in ranges for x in pair)
        print(
            f"  back_to_orig diffs vs seed: count={len(diffs)} ranges={rstr} "
            f"vals=({sorted(tail_vals_old)}, {sorted(tail_vals_new)})",
            flush=True,
        )
    finally:
        cleanup()


def main():
    import sys
    targets = sys.argv[1:] if len(sys.argv) > 1 else ["raddbg", "buster_self", "synthcpp_g"]
    for inp in targets:
        run_chain_for(inp)
    print("OVERLAY_CHAIN_ALL_PASS", flush=True)


if __name__ == "__main__":
    main()
