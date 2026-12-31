#!/usr/bin/env python3
"""attribute.py RUN OUT: PROTOCOL.md, A1 and B3. OUT gets a table for each share that is done; one that has its table is skipped. For the finds of version0.py, the merge on main that makes each one pass.

Finds are grouped first, so that one bisection serves many:
  gen      refusals by their message; wrong values, crashes and `beside` one by one
  calls    refusals by their words, wrong pairings one by one; where clang and gcc don't call each other, the case isn't a find (B3)
  tokfuzz  only those where a driver accepts what clang and gcc refuse, refuses what both accept, crashes or hangs; by who does what and the message
H's wf_gen can't replay the tokens of its `wide` mode (gen_parse_token knows two of the three modes), so tools/wf_gen_replay is H's gen.c with that line
corrected. A find is first tried on the merges that other finds have led to (wrong on the first parent, right on the merge) and bisected over main's first
parents between its revision and H otherwise. OUT has a line for each find that isn't only a difference in wording."""
import collections
import concurrent.futures
import json
import os
import pathlib
import re
import subprocess
import sys
import tempfile
import threading
import time

COV = pathlib.Path(os.environ.get("COV", "/dev/shm/cov"))
BUSTER = os.environ.get("BUSTER", "/home/user/buster")
HERE = pathlib.Path(__file__).resolve().parent
TOOLS = COV / "tools"
H = "00bf3038"
SAMPLE = 6  # finds of a group of refusals that are tried one by one; the rest take the group's merge


def sh(command, limit=120, **more):
    try:
        done = subprocess.run([str(c) for c in command], capture_output=True, text=True, errors="replace", timeout=limit, **more)
        return done.returncode, done.stdout, done.stderr
    except subprocess.TimeoutExpired:
        return 124, "", "out of time"


def chain(rev):
    lines = sh(["git", "-C", BUSTER, "rev-list", "--first-parent", "--reverse", "%s..%s" % (rev, H)])[1].split()
    return [rev] + [l[:8] for l in lines]


built = {}
lock = threading.Lock()


def driver(rev, which):
    with lock:
        gate = built.setdefault((rev, which), threading.Lock())
    with gate:
        path = COV / "bin" / rev / which
        if not path.exists():
            sh([HERE / "build-fast.sh", rev, which], 600)
        return path if path.exists() else None


memo = {}


def passes(find, rev):
    """Whether REV's drivers are right on the find's program. None if that can't be said."""
    key = (find["tool"], find["mode"], find["driver"], find["case"], rev)
    if key not in memo:
        memo[key] = judge(find, rev)
    return memo[key]


def judge(find, rev):
    if find["tool"] == "gen":
        path = driver(rev, find["driver"])
        if path is None:
            return None
        command = [TOOLS / "wf_gen_replay", "replay", find["case"], "--wf-cc", path] + (["--wf-arg", "-O2"] if find["driver"] == "opt" else [])
        out = sh(command)[1]
        last = out.strip().splitlines()[-1] if out.strip() else ""
        return True if last == "right" else False if last.startswith(("wrong", "refused", "crash")) else None
    if find["tool"] == "calls":
        cc, opt = driver(rev, "cc"), driver(rev, "opt")
        if cc is None or opt is None:
            return None
        out = sh([TOOLS / "wf_calls", "replay", find["case"], "--cc", cc, "--opt", opt])[1]
        last = out.strip().splitlines()[-1] if out.strip() else ""
        bad = set(r for r in re.split(r"[ ,]+", last) if ">" in r and "~" not in r)
        return not (bad & set(find["result"].split()))
    if find["tool"] == "tokfuzz":
        cc, opt = driver(rev, "cc"), driver(rev, "opt")
        if cc is None or opt is None:
            return None
        with tempfile.TemporaryDirectory(prefix="attribute-", dir="/dev/shm") as where:
            path = pathlib.Path(where) / "a.c"
            path.write_text(find["program"])
            values = COV / ("src-" + find["revision"])
            values = values / ("tests/wavefront/values" if (values / "tests/wavefront/values").is_dir() else "src/samples/compiler/values")
            got = [sh([p] + level + ["-w", "-I%s" % values, "-c", path, "-o", where + "/a.o"], 12)[0] for p, level in ((cc, []), (opt, ["-O2"]))]
        want_refusal = find["refs"] == "refuse"
        return all((g not in (0, 124) and 0 < g < 124) if want_refusal else g == 0 for g in got)
    if find["tool"] == "fuzz":  # a crash, a sanitizer's report or a time-out of buster-cc: any answer in time will do
        cc = driver(rev, "cc")
        if cc is None:
            return None
        with tempfile.TemporaryDirectory(prefix="attribute-", dir="/dev/shm") as where:
            path = pathlib.Path(where) / "a.c"
            path.write_text(find["program"], encoding="latin-1", errors="replace")
            return 0 <= sh([cc, "-w", "-c", path, "-o", where + "/a.o"], 12)[0] < 124
    return None


def group(find):
    """The key by which finds share a bisection, or None for a find that is only a difference in wording."""
    if find["tool"] == "gen":
        if find["result"] == "refused":
            message = re.sub(r"0x[0-9a-f]+|\d+", "N", re.sub(r"^/\S+: (error: )?", "", find["reason"].split(": ", 1)[-1]))
            return ("gen", find["driver"], "refused", message[:100])
        return ("gen", find["driver"], find["result"], find["case"])
    if find["tool"] == "calls" and ("clang>gcc" in find["result"] or "gcc>clang" in find["result"]):
        return None
    if find["tool"] == "calls":
        return ("calls", find["mode"], find["result"], find["case"] if ">-" not in find["result"] and "->" not in find["result"] else re.sub(r"\d+", "N", find["reason"])[:120])
    if find["tool"] == "tokfuzz":
        m = re.search(r"clang (\w+), gcc (\w+)$", find["reason"])
        if m is None or m.group(1) != m.group(2):
            return None
        find["refs"] = "refuse" if m.group(1) == "refuses" else "accept"
        cc = "refuses" if "cc:  refuses" in find["reason"] else "accepts" if "cc:  accepts" in find["reason"] else "breaks"
        opt = "refuses" if "opt: refuses" in find["reason"] else "accepts" if "opt: accepts" in find["reason"] else "breaks"
        if find["refs"] == "refuse" and cc == opt == "refuses":
            return None
        message = re.sub(r"\d+|'[^']*'", "N", find["reason"].split("refuses (rc=1):", 1)[-1].split(" | ")[0])
        return ("tokfuzz", find["refs"], cc, opt, message.strip()[:80])
    return (find["tool"], find["reason"][:160])


chains = {}
leaders = collections.OrderedDict()  # merge: its first parent
hits = collections.Counter()


def merge_of(find):
    """The merge that makes the find pass: its hash, or a word."""
    rev = find["revision"]
    steps = chains.setdefault(rev, chain(rev))
    if passes(find, rev):
        return "passes on its own revision"
    if passes(find, H) is not True:
        return "fails on H" if passes(find, H) is False else "can't be judged"
    with lock:
        known = [(m, p) for m, p in sorted(leaders.items(), key=lambda x: -hits[x[0]]) if m in steps]
    for merge, parent in known:
        if passes(find, merge) and passes(find, parent) is False:
            hits[merge] += 1
            return merge
    low, high = 0, len(steps) - 1
    while high - low > 1:
        middle = (low + high) // 2
        # A revision that can't say is stepped over.
        at = middle
        while at < high and passes(find, steps[at]) is None:
            at += 1
        if at == high:
            high = middle
        elif passes(find, steps[at]):
            high = at
        else:
            low = at
    with lock:
        leaders[steps[high]] = steps[high - 1]
    return steps[high]


def share(directory, out):
    finds = [json.loads(line) for line in (directory / "finds.jsonl").read_text().splitlines()]
    groups = collections.OrderedDict()
    wording = 0
    for f in finds:
        key = group(f)
        if key is None:
            wording += 1
        else:
            groups.setdefault(key, []).append(f)

    def work(members):
        tried = members[:SAMPLE]
        answers = [merge_of(f) for f in tried]
        common = collections.Counter(answers).most_common(1)[0][0]
        return [(f, answers[i] if i < len(answers) else common, "tried" if i < len(answers) else "as its group") for i, f in enumerate(members)]

    rows = []
    with concurrent.futures.ThreadPoolExecutor(int(os.environ.get("JOBS", "4"))) as pool:
        for part in pool.map(work, groups.values()):
            rows += part
    lines = ["revision\tseed\ttool\tmode\tdriver\tresult\tmerge\thow\tcpu\tcase\treason"]
    for f, merge, how in rows:
        lines.append("\t".join(str(x) for x in (f["revision"], f["seed"], f["tool"], f["mode"], f["driver"], f["result"], merge, how, f["cpu"], f["case"][:200], re.sub(r"\s+", " ", f["reason"])[:200])))
    out.write_text("\n".join(lines) + "\n")
    print("%s: %d finds, %d of them differences in wording or between the references, %d groups: %s" % (out.stem, len(finds), wording, len(groups), dict(collections.Counter(m for _, m, _ in rows).most_common(6))), flush=True)


def main():
    out = pathlib.Path(sys.argv[2])
    out.mkdir(parents=True, exist_ok=True)
    # Merges that an earlier run had led to: tried first, and checked like any other.
    for merge in (HERE.parent / "pilot/version0-known-merges.txt").read_text().split():
        leaders[merge] = sh(["git", "-C", BUSTER, "rev-parse", "--short=8", merge + "^1"])[1].strip()
    while True:
        done = sorted(p.parent for p in pathlib.Path(sys.argv[1]).glob("*/*/*/done.json"))
        todo = [d for d in done if not (out / ("-".join(d.parts[-3:]) + ".tsv")).exists()]
        for d in todo:
            share(d, out / ("-".join(d.parts[-3:]) + ".tsv"))
        if not todo and len(done) >= int(os.environ.get("SHARES", "180")):
            break
        if not todo:
            time.sleep(20)


if __name__ == "__main__":
    main()
