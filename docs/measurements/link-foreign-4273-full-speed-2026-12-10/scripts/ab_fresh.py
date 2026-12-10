#!/usr/bin/env python3
import os, statistics, sys, time

def out_path(args):
    for i, a in enumerate(args):
        if a == "-o" and i + 1 < len(args):
            return a[2:] if len(a) > 2 else args[i + 1]
        if a.startswith("-o") and len(a) > 2:
            return a[2:]
    return None

def load_entries(list_path, names):
    entries = {}
    with open(list_path) as f:
        for line in f:
            line = line.rstrip("\n")
            if not line:
                continue
            parts = line.split("\t")
            who = parts[0]
            if who in names:
                entries[who] = (parts[1], parts[2], parts[3:])
    return [n for n in names if n in entries], entries

def run_one(pin, cwd, args):
    out = out_path(args)
    if out and os.path.exists(out):
        os.unlink(out)
    old_cwd = os.getcwd()
    os.chdir(cwd)
    cmd = (["taskset", "-c", pin] if pin != "all" else []) + args
    env = os.environ.copy()
    if "BUSTER_HUGE_PAGES_OVERRIDE" in env:
        val = env.pop("BUSTER_HUGE_PAGES_OVERRIDE")
        if val != "":
            env["BUSTER_HUGE_PAGES"] = val
        else:
            env.pop("BUSTER_HUGE_PAGES", None)
    devnull = os.open("/dev/null", os.O_RDWR)
    fa = [(os.POSIX_SPAWN_DUP2, devnull, 0), (os.POSIX_SPAWN_DUP2, devnull, 1), (os.POSIX_SPAWN_DUP2, devnull, 2)]
    t0 = time.monotonic_ns()
    pid = os.posix_spawnp(cmd[0], cmd, env, file_actions=fa)
    _, st, ru = os.wait4(pid, 0)
    dt_us = (time.monotonic_ns() - t0) / 1000.0
    os.close(devnull)
    os.chdir(old_cwd)
    code = os.waitstatus_to_exitcode(st)
    return dt_us, ru.ru_utime * 1e6, ru.ru_stime * 1e6, ru.ru_minflt, code

def main():
    list_path, out_tsv, label = sys.argv[1], sys.argv[2], sys.argv[3]
    names = sys.argv[4].split(",")
    warmups = int(sys.argv[5]) if len(sys.argv) > 5 else 2
    rounds = int(sys.argv[6]) if len(sys.argv) > 6 else 11
    order, entries = load_entries(list_path, names)
    os.makedirs(os.path.dirname(out_tsv), exist_ok=True)
    inp = os.path.basename(list_path).split(".")[0]
    os.makedirs(f"/dev/shm/4273-speed/{inp}", exist_ok=True)
    for _ in range(warmups):
        for who in order:
            pin, cwd, args = entries[who]
            _, _, _, _, code = run_one(pin, cwd, args)
            if code != 0:
                raise SystemExit(f"FRESH WARMUP FAIL {label} {who} exit={code}")
    samples = {who: [] for who in order}
    rows = ["name\tround\twall_us\tuser_us\tsys_us\tminflt\tstatus\n"]
    for r in range(rounds):
        rot = order[r % len(order):] + order[:r % len(order)]
        for who in rot:
            pin, cwd, args = entries[who]
            wall_us, u_us, s_us, minflt, code = run_one(pin, cwd, args)
            samples[who].append((wall_us, u_us, s_us, minflt))
            rows.append(f"{who}\t{r}\t{wall_us:.1f}\t{u_us:.1f}\t{s_us:.1f}\t{minflt}\t{code}\n")
            if code != 0:
                raise SystemExit(f"FRESH FAIL {label} {who} round={r} exit={code}")
            time.sleep(0.01)
    with open(out_tsv, "w") as f:
        f.writelines(rows)
    for who in order:
        w_med = statistics.median(x[0] for x in samples[who]) / 1000.0
        u_med = statistics.median(x[1] for x in samples[who]) / 1000.0
        s_med = statistics.median(x[2] for x in samples[who]) / 1000.0
        flt_med = int(statistics.median(x[3] for x in samples[who]))
        print(f"{label:12s} {who:10s} med={w_med:7.3f} ms (user={u_med:6.2f} sys={s_med:6.2f} minflt={flt_med})")
    os.system(f"rm -rf /dev/shm/4273-speed/{inp}")

if __name__ == "__main__":
    main()
