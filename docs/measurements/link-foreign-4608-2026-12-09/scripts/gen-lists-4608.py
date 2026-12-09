#!/usr/bin/env python3
import glob
import os

HOME = os.path.expanduser("~")
SRC_LISTS = os.path.join(HOME, "buster-fast-bench", "4273-antigravity", "lists", "wave5")
DST_LISTS = os.path.join(HOME, "buster-fast-bench", "4608-antigravity", "lists")
BIN_MAIN = os.path.join(HOME, "buster-fast-bench", "4608-antigravity", "bin", "buster-ld-main")
BIN_CUR = os.path.join(HOME, "buster-fast-bench", "4608-antigravity", "bin", "buster-ld-cur")


def rewrite_out_dir(args, old_shm="/dev/shm/4273-antigravity/", new_shm="/dev/shm/4608-antigravity/"):
    return [a.replace(old_shm, new_shm) for a in args]


def main():
    os.makedirs(DST_LISTS, exist_ok=True)
    for src in sorted(glob.glob(os.path.join(SRC_LISTS, "*.list"))):
        base = os.path.basename(src)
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
        out_path_tok = "/dev/shm/4608-antigravity/" + base.split(".")[0]
        main_cols = [f"main{suf}", ld_row[1], ld_row[2], BIN_MAIN] + rewrite_out_dir(ld_row[4:])
        cur_cols = [f"cur{suf}", ld_row[1], ld_row[2], BIN_CUR] + rewrite_out_dir(ld_row[4:])
        # Ensure main and cur write to distinct names during linkbench (all inside the same shm wl dir).
        for idx, tag in ((main_cols, "main"), (cur_cols, "cur")):
            for i in range(4, len(idx) - 1):
                if idx[i] == "-o":
                    idx[i + 1] = f"{out_path_tok}/{tag}{suf}.out"
                elif idx[i].startswith("-o") and len(idx[i]) > 2:
                    idx[i] = f"-o{out_path_tok}/{tag}{suf}.out"
        all_rows = kept_rows + [main_cols, cur_cols]
        dst = os.path.join(DST_LISTS, base)
        with open(dst, "w") as out:
            for cols in all_rows:
                out.write("\t".join(cols) + "\n")
    print(f"Generated {len(glob.glob(os.path.join(DST_LISTS, '*.list')))} list files in {DST_LISTS}")


if __name__ == "__main__":
    main()
