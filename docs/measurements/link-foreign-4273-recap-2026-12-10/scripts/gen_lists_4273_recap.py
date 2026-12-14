#!/usr/bin/env python3
import glob
import os

HOME = os.path.expanduser("~")
SRC_LISTS = os.path.join(HOME, "buster-fast-bench", "4273-antigravity", "lists", "wave6")
DST_LISTS = os.path.join(HOME, "buster-fast-bench", "4273-recap-antigravity", "lists")
BIN_BUSTER = os.path.join(HOME, "buster-fast-bench", "4273-recap-antigravity", "bin", "buster-ld")

WORKLOADS = {
    "hello_pie",
    "hello_static",
    "sqlite_o",
    "sqlite_g",
    "raddbg",
    "synth_o",
    "synth_g",
    "buster_self",
    "synthcpp_o",
    "synthcpp_g",
}


def rewrite_out_dir(args):
    return [a.replace("/dev/shm/4273-antigravity/", "/dev/shm/4273-recap/") for a in args]


def main():
    os.makedirs(DST_LISTS, exist_ok=True)
    count = 0
    for src in sorted(glob.glob(os.path.join(SRC_LISTS, "*.list"))):
        base = os.path.basename(src)
        wl = base.split(".")[0]
        if wl not in WORKLOADS:
            continue
        is_1t = base.endswith(".1t.list")
        want_ld = "buster_ld_1t" if is_1t else "buster_ld"
        suf = "_1t" if is_1t else ""
        kept_rows = []
        ld_row = None
        with open(src) as f:
            for line in f:
                line = line.rstrip("\n")
                if not line:
                    continue
                cols = line.split("\t")
                name = cols[0]
                if name.startswith(("bald", "wild", "mold", "lld")):
                    cols[3:] = rewrite_out_dir(cols[3:])
                    kept_rows.append(cols)
                elif name == want_ld:
                    ld_row = cols
        assert ld_row is not None, f"missing {want_ld} in {src}"
        out_path_tok = "/dev/shm/4273-recap/" + wl
        buster_cols = [f"buster{suf}", ld_row[1], ld_row[2], BIN_BUSTER] + rewrite_out_dir(ld_row[4:])
        for i in range(4, len(buster_cols) - 1):
            if buster_cols[i] == "-o":
                buster_cols[i + 1] = f"{out_path_tok}/buster{suf}.out"
            elif buster_cols[i].startswith("-o") and len(buster_cols[i]) > 2:
                buster_cols[i] = f"-o{out_path_tok}/buster{suf}.out"
        all_rows = kept_rows + [buster_cols]
        dst = os.path.join(DST_LISTS, base)
        with open(dst, "w") as out:
            for cols in all_rows:
                out.write("\t".join(cols) + "\n")
        count += 1
    print(f"Generated {count} list files in {DST_LISTS}")


if __name__ == "__main__":
    main()
