#!/usr/bin/env python3
import glob
import os
import re
import shutil
import statistics
import subprocess
import sys
import time

D = os.path.expanduser("~/buster-fast-bench/4273-recap-antigravity")
WORKLOADS = ["synth_o", "synth_g", "buster_self", "synthcpp_o", "synthcpp_g"]


def parse_row(wl, mode):
    path = os.path.join(D, "lists", f"{wl}.{mode}.list")
    want = "buster_1t" if mode == "1t" else "buster"
    with open(path) as f:
        for line in f:
            parts = line.rstrip("\n").split("\t")
            if parts and parts[0] == want:
                return parts[1], parts[2], parts[3:]
    raise RuntimeError(f"missing {want} in {path}")


def out_path(args):
    for i, a in enumerate(args):
        if a == "-o" and i + 1 < len(args):
            return args[i + 1]
        if a.startswith("-o") and len(a) > 2:
            return a[2:]
    return None


def compute_io_bytes(cwd, args, out_elf):
    lib_dirs = []
    explicit_files = []
    lib_names = []
    i = 1
    while i < len(args):
        a = args[i]
        if a == "-o" and i + 1 < len(args):
            i += 2
            continue
        if a in ("--lanes", "-m", "-dynamic-linker", "-rpath", "-soname", "-h", "-z", "-u", "--sysroot") and i + 1 < len(args):
            i += 2
            continue
        if a == "-L" and i + 1 < len(args):
            lib_dirs.append(args[i + 1])
            i += 2
            continue
        if a.startswith("-L") and len(a) > 2:
            lib_dirs.append(a[2:])
            i += 1
            continue
        if a == "-l" and i + 1 < len(args):
            lib_names.append(args[i + 1])
            i += 2
            continue
        if a.startswith("-l") and len(a) > 2:
            lib_names.append(a[2:])
            i += 1
            continue
        if a.startswith("-"):
            i += 1
            continue
        p = a if os.path.isabs(a) else os.path.join(cwd, a)
        if os.path.isfile(p):
            explicit_files.append(os.path.realpath(p))
        i += 1

    explicit_bytes = sum(os.path.getsize(p) for p in set(explicit_files))
    resolved_libs = []
    for lib in lib_names:
        for d in lib_dirs:
            dp = d if os.path.isabs(d) else os.path.join(cwd, d)
            found = None
            for ext in (".so", ".a"):
                cand = os.path.join(dp, f"lib{lib}{ext}")
                if os.path.isfile(cand):
                    found = os.path.realpath(cand)
                    break
            if found:
                resolved_libs.append(found)
                break
    all_bytes = sum(os.path.getsize(p) for p in set(explicit_files + resolved_libs))
    out_bytes = os.path.getsize(out_elf) if os.path.exists(out_elf) else 0
    return {
        "explicit_count": len(set(explicit_files)),
        "explicit_bytes": explicit_bytes,
        "resolved_lib_count": len(set(resolved_libs)),
        "total_in_bytes": all_bytes,
        "out_bytes": out_bytes,
    }


def wait4_once(cmd, cwd):
    t0 = time.monotonic_ns()
    pid = os.fork()
    if pid == 0:
        try:
            os.chdir(cwd)
            devnull = os.open(os.devnull, os.O_RDWR)
            os.dup2(devnull, 0)
            os.dup2(devnull, 1)
            os.dup2(devnull, 2)
            if devnull > 2:
                os.close(devnull)
            os.execvp(cmd[0], cmd)
        finally:
            os._exit(127)
    _, status, ru = os.wait4(pid, 0)
    dt_ms = (time.monotonic_ns() - t0) / 1e6
    if not os.WIFEXITED(status) or os.WEXITSTATUS(status) != 0:
        raise RuntimeError(f"cmd failed status={status}: {cmd[:4]}")
    return {
        "wall_ms": dt_ms,
        "user_ms": ru.ru_utime * 1000.0,
        "sys_ms": ru.ru_stime * 1000.0,
        "rss_mb": ru.ru_maxrss / 1024.0,
        "minflt": ru.ru_minflt,
    }


def run_one(wl):
    phases_dir = os.path.join(D, "results", "phases")
    perf_dir = os.path.join(D, "results", "perf")
    os.makedirs(phases_dir, exist_ok=True)
    os.makedirs(perf_dir, exist_ok=True)
    shm_wl = f"/dev/shm/4273-recap/{wl}"
    shutil.rmtree(shm_wl, ignore_errors=True)
    os.makedirs(shm_wl, exist_ok=True)
    try:
        io_info = None
        for mode in ("mt", "1t"):
            pin, cwd, args = parse_row(wl, mode)
            prefix = ["taskset", "-c", pin] if pin != "all" else []
            out = out_path(args)

            # Warm output file twice
            for _ in range(2):
                wait4_once(prefix + args, cwd)
            if mode == "mt" and out:
                io_info = compute_io_bytes(cwd, args, out)

            # 5 clean wait4 runs for exact wall/user/sys/RSS/minflt
            ru_runs = [wait4_once(prefix + args, cwd) for _ in range(5)]
            ru_med = {k: statistics.median(r[k] for r in ru_runs) for k in ru_runs[0]}
            tot_cpu = ru_med["user_ms"] + ru_med["sys_ms"]
            ru_med["sys_pct"] = (100.0 * ru_med["sys_ms"] / tot_cpu) if tot_cpu > 0.0 else 0.0
            with open(os.path.join(perf_dir, f"{wl}.{mode}.rusage.tsv"), "w") as f:
                for k, v in ru_med.items():
                    f.write(f"{k}\t{v:.4f}\n")

            # Unmultiplexed perf stat -r 5 (4 hardware counters fit Zen 5 PMU)
            stat_path = os.path.join(perf_dir, f"{wl}.{mode}.stat.txt")
            perf_events = "task-clock,context-switches,cpu-migrations,page-faults,cycles,instructions,branches,branch-misses"
            subprocess.run(
                ["perf", "stat", "-r", "5", "-e", perf_events, "-o", stat_path, "--"] + prefix + args,
                cwd=cwd,
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
                check=True,
            )

            # --time x 5 warm runs
            tlines = []
            for _ in range(5):
                r = subprocess.run(prefix + args + ["--time"], cwd=cwd, capture_output=True, text=True)
                tlines.append(r.stdout + r.stderr + f"exit {r.returncode}\n")
                if r.returncode != 0:
                    raise RuntimeError(f"--time failed {wl}.{mode}: {r.stderr}")
            with open(os.path.join(phases_dir, f"{wl}.{mode}.time.txt"), "w") as f:
                f.writelines(tlines)

            # perf record on mt only
            if mode == "mt":
                pdata = os.path.join(shm_wl, "perf.data")
                subprocess.run(
                    ["perf", "record", "-q", "-F", "20000", "-g", "-o", pdata, "--"] + prefix + args,
                    cwd=cwd,
                    stdout=subprocess.DEVNULL,
                    stderr=subprocess.DEVNULL,
                    check=True,
                )
                sym_rep = subprocess.run(
                    ["perf", "report", "-i", pdata, "--no-children", "-g", "none", "--sort", "symbol", "--percent-limit", "0.5", "--stdio"],
                    capture_output=True,
                    text=True,
                    check=True,
                )
                sym_lines = [ln for ln in sym_rep.stdout.splitlines() if ln.strip() and not ln.startswith("# Samples")][:45]
                with open(os.path.join(perf_dir, f"{wl}.{mode}.symbols.txt"), "w") as f:
                    f.write("\n".join(sym_lines) + "\n")
                for p in glob.glob(pdata + "*"):
                    os.unlink(p)

        if io_info is not None:
            with open(os.path.join(perf_dir, f"{wl}.io.tsv"), "w") as f:
                for k, v in io_info.items():
                    f.write(f"{k}\t{v}\n")
        print(f"[CEILING DONE] {wl}", flush=True)
    finally:
        shutil.rmtree(shm_wl, ignore_errors=True)


def parse_time_file(path):
    blocks = []
    cur = None
    with open(path) as f:
        for line in f:
            m = re.match(r"(?:link-foreign|buster-ld):\s+([0-9.]+)\s+ms", line)
            if m:
                cur = {"total": float(m.group(1))}
                continue
            if cur is None:
                continue
            m = re.match(r"\s+(resolve|convert|write)\s+([0-9.]+)\s+ms(.*)", line)
            if m:
                sec, val, rest = m.group(1), float(m.group(2)), m.group(3)
                cur[sec] = val
                for sub_k, sub_v in re.findall(r"(headers|symbols|relocations|debug|chunks|open)\s+([0-9.]+)", rest):
                    cur[f"{sec}.{sub_k}"] = float(sub_v)
            elif line.startswith("exit "):
                blocks.append(cur)
                cur = None
    if not blocks:
        return {}
    keys = sorted({k for b in blocks for k in b})
    return {k: statistics.median(b[k] for b in blocks if k in b) for k in keys if all(k in b for b in blocks)}


def parse_perf_stat(path):
    txt = open(path).read()
    out = {}
    m = re.search(r"([0-9,.]+)\s+msec\s+task-clock(?:\s+#\s+([0-9.]+)\s+CPUs utilized)?", txt)
    if m:
        out["task_clock_ms"] = float(m.group(1).replace(",", ""))
        if m.group(2):
            out["cpus"] = float(m.group(2))
    m_wall = re.search(r"([0-9.]+)\s+(?:\+-\s+[0-9.]+\s+)?seconds time elapsed", txt)
    if m_wall:
        out["wall_ms"] = float(m_wall.group(1)) * 1000.0
    for key, pat in [
        ("faults", r"([0-9,]+)\s+page-faults"),
        ("cycles", r"([0-9,]+)\s+(?:cpu-)?cycles"),
        ("instructions", r"([0-9,]+)\s+instructions"),
        ("branches", r"([0-9,]+)\s+branches"),
        ("branch_misses", r"([0-9,]+)\s+branch-misses"),
    ]:
        m = re.search(pat, txt)
        if m:
            out[key] = int(m.group(1).replace(",", ""))
    if "cpus" not in out and out.get("wall_ms", 0.0) > 0.0 and "task_clock_ms" in out:
        out["cpus"] = out["task_clock_ms"] / out["wall_ms"]
    if out.get("cycles", 0) > 0 and "instructions" in out:
        out["ipc"] = out["instructions"] / out["cycles"]
    if out.get("branches", 0) > 0 and "branch_misses" in out:
        out["branch_misses_pct"] = 100.0 * out["branch_misses"] / out["branches"]
    return out


def parse_rusage(path):
    out = {}
    if os.path.exists(path):
        with open(path) as f:
            for ln in f:
                k, v = ln.rstrip("\n").split("\t")
                out[k] = float(v)
    return out


def parse_top_syms(path, limit=6):
    res = []
    if not os.path.exists(path):
        return res
    for line in open(path):
        m = re.match(r"\s*([0-9.]+)%\s+(?:\S+\s+)?\[([^\]]+)\]\s+(\S+)", line)
        if m:
            pct, scope, sym = m.group(1), m.group(2), m.group(3)
            label = f"[k] {sym}" if scope == "k" else sym
            res.append(f"{label} ({pct}%)")
            if len(res) >= limit:
                break
    return res


def summarize():
    perf_dir = os.path.join(D, "results", "perf")
    phases_dir = os.path.join(D, "results", "phases")
    lines = ["# `#4273` Machine-Ceiling Profile on Ryzen 7 9700X", ""]
    lines.append("## Hardware Utilization, Throughput & Counters (`buster-ld` warm output)")
    lines.append("")
    lines.append("| Workload | Mode | Input objs (MB) | Input+libs (MB) | Output (MB) | Warm wall (ms) | Effective I/O (GB/s) | CPUs utilized | Scaling vs 1t | IPC | Kernel sys% | RSS (MB) | Page faults | Branch miss% |")
    lines.append("| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    mt_walls, ot_walls = {}, {}
    for wl in WORKLOADS:
        io = {}
        with open(os.path.join(perf_dir, f"{wl}.io.tsv")) as f:
            for ln in f:
                k, v = ln.rstrip("\n").split("\t")
                io[k] = int(v)
        for mode in ("1t", "mt"):
            ps = parse_perf_stat(os.path.join(perf_dir, f"{wl}.{mode}.stat.txt"))
            ru = parse_rusage(os.path.join(perf_dir, f"{wl}.{mode}.rusage.tsv"))
            wall_ms = ru.get("wall_ms", ps.get("wall_ms", 0.0))
            if mode == "1t":
                ot_walls[wl] = wall_ms
            else:
                mt_walls[wl] = wall_ms
            scale = f"{ot_walls[wl] / wall_ms:.2f}x" if mode == "mt" and wall_ms > 0 else "1.00x"
            in_exp_mb = io["explicit_bytes"] / 1e6
            in_all_mb = io["total_in_bytes"] / 1e6
            out_mb = io["out_bytes"] / 1e6
            gbps = ((io["explicit_bytes"] + io["out_bytes"]) / 1e9) / (wall_ms / 1000.0) if wall_ms > 0 else 0.0
            cpus = ps.get("cpus", 0.0)
            ipc = ps.get("ipc", 0.0)
            sys_pct = ru.get("sys_pct", 0.0)
            rss_mb = ru.get("rss_mb", 0.0)
            faults = ps.get("faults", int(ru.get("minflt", 0)))
            bm = ps.get("branch_misses_pct", 0.0)
            lines.append(
                f"| `{wl}` | `{mode}` | {in_exp_mb:.1f} | {in_all_mb:.1f} | {out_mb:.1f} | "
                f"{wall_ms:.2f} | {gbps:.2f} | {cpus:.2f} | {scale} | {ipc:.2f} | {sys_pct:.1f}% | {rss_mb:.1f} | {faults} | {bm:.2f}% |"
            )
    lines.append("")
    lines.append("## Stage Breakdown (`buster-ld --time`, median of 5 warm runs, ms)")
    lines.append("")
    lines.append("| Workload | Mode | total | resolve (hdrs / syms) | convert (relocs / debug) | write (chunks) |")
    lines.append("| --- | --- | ---: | --- | --- | --- |")
    for wl in WORKLOADS:
        for mode in ("1t", "mt"):
            t = parse_time_file(os.path.join(phases_dir, f"{wl}.{mode}.time.txt"))
            if not t:
                continue
            tot = t.get("total", 0.0)
            res = t.get("resolve", 0.0)
            rh = t.get("resolve.headers", 0.0)
            rs = t.get("resolve.symbols", 0.0)
            conv = t.get("convert", 0.0)
            cr = t.get("convert.relocations", 0.0)
            cd = t.get("convert.debug", 0.0)
            wr = t.get("write", 0.0)
            wc = t.get("write.chunks", 0.0)
            lines.append(
                f"| `{wl}` | `{mode}` | {tot:.2f} | {res:.2f} ({rh:.2f} / {rs:.2f}) | {conv:.2f} ({cr:.2f} / {cd:.2f}) | {wr:.2f} ({wc:.2f}) |"
            )
    lines.append("")
    lines.append("## Top CPU Hotspots (`perf record -F 20000`, default lanes `mt`)")
    lines.append("")
    for wl in WORKLOADS:
        syms = parse_top_syms(os.path.join(perf_dir, f"{wl}.mt.symbols.txt"), limit=6)
        lines.append(f"- **`{wl}`:** " + ", ".join(f"`{s}`" for s in syms))
    out_md = os.path.join(D, "results", "ceiling.md")
    with open(out_md, "w") as f:
        f.write("\n".join(lines) + "\n")
    sys.stdout.write("\n".join(lines) + "\n")


def main():
    cmd = sys.argv[1]
    if cmd == "run":
        run_one(sys.argv[2])
    elif cmd == "summarize":
        summarize()
    else:
        raise SystemExit(f"unknown cmd {cmd}")


if __name__ == "__main__":
    main()
