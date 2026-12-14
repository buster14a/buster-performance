#!/usr/bin/env python3
import os
import shutil
import socket
import statistics
import struct
import subprocess
import time

D_4610 = os.path.expanduser("~/buster-fast-bench/4610-antigravity")
LISTS_DIR = os.path.expanduser("~/buster-fast-bench/4273-antigravity/lists/wave6")
BLD = os.path.join(D_4610, "bin", "buster-ld-cur")
LDC = os.path.join(D_4610, "bin", "buster-ldc-cur")
MAGIC = 0x36444C42


def load_list_row(workload, mode, key):
    path = os.path.join(LISTS_DIR, f"{workload}.{mode}.list")
    with open(path) as f:
        for line in f:
            parts = line.rstrip("\n").split("\t")
            if parts and parts[0] == key:
                return parts[1], parts[2], parts[3:]
    raise RuntimeError(f"missing {key} in {path}")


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


def encode_wire_frame(kind, cwd, fwd_args):
    parts = bytearray()
    cwd_b = os.fsencode(cwd)
    parts.extend(struct.pack("<I", len(cwd_b)))
    parts.extend(cwd_b)
    parts.append(0)
    if kind == 0:
        for a in fwd_args:
            ab = os.fsencode(a)
            parts.extend(struct.pack("<I", len(ab)))
            parts.extend(ab)
            parts.append(0)
    hdr = struct.pack("<IIII", MAGIC, kind, len(fwd_args) if kind == 0 else 0, len(parts))
    return hdr + bytes(parts)


def rpc_once(sock_path, frame):
    with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM | socket.SOCK_CLOEXEC) as s:
        s.connect(sock_path)
        s.sendall(frame)
        resp = bytearray()
        while len(resp) < 12:
            chunk = s.recv(12 - len(resp))
            if not chunk:
                raise RuntimeError("short read on wire response header")
            resp.extend(chunk)
        magic, exit_code, stderr_bytes = struct.unpack("<IiI", bytes(resp))
        if magic != MAGIC:
            raise RuntimeError(f"bad response magic {magic:#x}")
        err = bytearray()
        while len(err) < stderr_bytes:
            chunk = s.recv(stderr_bytes - len(err))
            if not chunk:
                raise RuntimeError("short read on wire response stderr")
            err.extend(chunk)
        if exit_code != 0:
            raise RuntimeError(f"wire RPC exit={exit_code}: {err.decode('utf-8', errors='replace')}")


def measure_split(inp, mode="mt", warmups=5, rounds=25):
    suf = "_1t" if mode == "1t" else ""
    pin, cwd, bld_full = load_list_row(inp, mode, f"buster_ld{suf}")
    _, _, base_full = load_list_row(inp, mode, f"base{suf}")

    wdir = f"/dev/shm/4610-antigravity/warm0-split/{inp}.{mode}"
    shutil.rmtree(wdir, ignore_errors=True)
    os.makedirs(wdir, exist_ok=True)
    sock = os.path.join(wdir, "ld.sock")
    daemon_log = os.path.join(wdir, "daemon.log")
    work_o = os.path.join(wdir, "work.o")
    ld_out = os.path.join(wdir, "ld.out")
    daemon_proc = None

    orig_aff = None
    if pin != "all":
        orig_aff = os.sched_getaffinity(0)
        os.sched_setaffinity(0, {int(c) for c in pin.split(",")})

    try:
        lanes = "1" if mode == "1t" else "8"
        with open(daemon_log, "w") as lf:
            daemon_proc = subprocess.Popen(
                [BLD, "--daemon", "--socket", sock, "--lanes", lanes],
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
        assert ping_ok, f"daemon failed for {inp}.{mode}"

        ld_args, orig_obj = rewrite_buster_args(bld_full[1:], ld_out, work_o)
        if "--build-id" not in base_full:
            ld_args = [x for x in ld_args if x != "--build-id"]
        shutil.copy2(orig_obj, work_o)

        # Seed once
        r0 = subprocess.run([LDC, "--socket", sock] + ld_args, cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
        if r0.returncode != 0:
            raise RuntimeError(f"seed failed {inp}.{mode}: {r0.stderr}")

        # 1. buster-ldc-cur end-to-end warm0
        e2e_us = []
        for i in range(warmups + rounds):
            t0 = time.monotonic_ns()
            r = subprocess.run([LDC, "--socket", sock] + ld_args, cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
            dt_us = (time.monotonic_ns() - t0) / 1000.0
            if r.returncode != 0:
                raise RuntimeError(f"ldc warm0 failed {inp}.{mode}: {r.stderr}")
            if i >= warmups:
                e2e_us.append(dt_us)

        # 2. Direct Python AF_UNIX BLD6 client (no spawn/exec)
        fwd_args = ld_args[1:] if ld_args and ld_args[0] == "link-foreign" else ld_args
        frame = encode_wire_frame(0, cwd, fwd_args)
        srv_us = []
        for i in range(warmups + rounds):
            t0 = time.monotonic_ns()
            rpc_once(sock, frame)
            dt_us = (time.monotonic_ns() - t0) / 1000.0
            if i >= warmups:
                srv_us.append(dt_us)

        e2e_med = statistics.median(e2e_us)
        e2e_min = min(e2e_us)
        srv_med = statistics.median(srv_us)
        srv_min = min(srv_us)
        client_med = e2e_med - srv_med
        return {
            "workload": inp,
            "mode": mode,
            "argc": len(fwd_args),
            "wire_bytes": len(frame),
            "e2e_med_us": e2e_med,
            "e2e_min_us": e2e_min,
            "srv_med_us": srv_med,
            "srv_min_us": srv_min,
            "client_med_us": client_med,
        }
    finally:
        if orig_aff is not None:
            os.sched_setaffinity(0, orig_aff)
        if daemon_proc is not None and daemon_proc.poll() is None:
            try:
                subprocess.run([BLD, "--stop", "--socket", sock], capture_output=True, timeout=5)
                daemon_proc.wait(timeout=3)
            except Exception:
                daemon_proc.kill()
                daemon_proc.wait()
        shutil.rmtree(wdir, ignore_errors=True)


def main():
    lines = []
    lines.append("# warm0 Client-vs-Server Split (BLD6, Pass 5)")
    lines.append("")
    lines.append("| Workload | Mode | argc | wire B | ldc e2e med (us) | e2e min (us) | AF_UNIX srv med (us) | srv min (us) | implied client spawn+exec (us) | srv share |")
    lines.append("| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    for inp in ("synth_o", "synthcpp_g", "buster_self"):
        for mode in ("mt", "1t"):
            r = measure_split(inp, mode)
            share = 100.0 * r["srv_med_us"] / r["e2e_med_us"] if r["e2e_med_us"] > 0 else 0.0
            lines.append(
                f"| {r['workload']} | {r['mode']} | {r['argc']} | {r['wire_bytes']} | "
                f"{r['e2e_med_us']:.1f} | {r['e2e_min_us']:.1f} | "
                f"{r['srv_med_us']:.1f} | {r['srv_min_us']:.1f} | "
                f"{r['client_med_us']:.1f} | {share:.1f}% |"
            )
    out_txt = "\n".join(lines) + "\n"
    out_path = os.path.join(D_4610, "results", "warm0_split.txt")
    with open(out_path, "w") as f:
        f.write(out_txt)
    print(out_txt, end="", flush=True)


if __name__ == "__main__":
    main()
