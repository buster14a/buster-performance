#!/usr/bin/env python3
import os, subprocess, sys

def main():
    out_dir = sys.argv[1]
    warmups = int(sys.argv[2])
    rounds = int(sys.argv[3])
    inps = sys.argv[4:]
    D = os.path.expanduser("~/buster-fast-bench/4273-speed-antigravity")
    LB = os.path.expanduser("~/buster-fast-bench/linkers-claude/bin/linkbench")
    os.makedirs(out_dir, exist_ok=True)
    for inp in inps:
        os.makedirs(f"/dev/shm/4273-speed/{inp}", exist_ok=True)
        cur_line = None
        with open(f"{D}/lists/ab/{inp}.mt.list") as f:
            for line in f:
                if line.startswith("cur_ld\t"):
                    cur_line = line
                    break
        if cur_line is None:
            raise SystemExit(f"no cur_ld for {inp}")
        tmp = f"/dev/shm/4273-speed/ab_thp_{inp}.list"
        parts = cur_line.split("\t")
        assert parts[3].endswith("/buster-ld-cur"), parts[3]
        with open(tmp, "w") as f:
            f.write("\t".join(["thp_off"] + parts[1:3] + [f"{D}/bin/cur-thp-off"] + parts[4:]))
            f.write("\t".join(["thp_on"] + parts[1:3] + [f"{D}/bin/cur-thp-on"] + parts[4:]))
        with open(f"{out_dir}/{inp}.mt.tsv", "w") as f_out, open(f"{out_dir}/{inp}.mt.err", "w") as f_err:
            r = subprocess.run([LB, tmp, str(warmups), str(rounds), "2", "45"], stdout=f_out, stderr=f_err)
        with open(f"{out_dir}/{inp}.mt.err") as f_err:
            sys.stdout.write(f"=== {inp} ===\n" + f_err.read())
        os.system(f"rm -rf /dev/shm/4273-speed/{inp} {tmp}")
        if r.returncode != 0:
            raise SystemExit(f"linkbench failed for {inp}: {r.returncode}")

if __name__ == "__main__":
    main()
