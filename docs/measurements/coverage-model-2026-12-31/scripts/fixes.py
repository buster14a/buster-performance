#!/usr/bin/env python3
"""fixes.py ISSUES.json OUT.tsv NUMBER...: for each report the pull request that fixed it, its merge on main and that merge's first parent.

The pull request is the one that merged within ten minutes of the issue's closing and names it, or else the newest merge before the closing
whose branch's commits or pull request name the issue. `how` says which."""
import datetime
import json
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

BUSTER = os.environ.get("BUSTER", "/home/user/buster")
issues = {i["number"]: i for i in json.load(open(sys.argv[1]))}


def git(*arguments):
    return subprocess.run(["git", "-C", BUSTER] + list(arguments), capture_output=True, text=True).stdout


def when(text):
    return datetime.datetime.fromisoformat(text.replace("Z", "+00:00"))


merges = []  # (time, merge, first parent, pull request)
for line in git("log", "--first-parent", "--format=%H %P|%cI|%s", "--since=2026-12-23", "origin/main").splitlines():
    hashes, time, subject = line.split("|", 2)
    m = re.match(r"Merge pull request #(\d+) ", subject)
    if m and len(hashes.split()) > 1:  # not where a shallow clone ends
        merge, first = hashes.split()[:2]
        merges.append((when(time), merge[:8], first[:8], int(m.group(1))))
by_pull = {m[3]: m for m in merges}


def named(pull, number):
    merge = by_pull[pull]
    return re.search(r"#%d\b" % number, git("log", "--format=%B", "%s..%s" % (merge[2], merge[1]))) is not None


def fix(number):
    issue = issues[number]
    if issue["closed_at"] is None:
        return (number, "open", "", "", "", "")
    closed = when(issue["closed_at"])
    events = json.loads(subprocess.run(["gh", "api", "repos/buster14a/buster/issues/%d/timeline?per_page=100" % number], capture_output=True, text=True).stdout or "[]")
    pulls = {e["source"]["issue"]["number"] for e in events if e.get("event") == "cross-referenced" and (e["source"]["issue"].get("pull_request") or {}).get("merged_at")}
    pulls &= set(by_pull)
    near = [p for p in pulls if abs((by_pull[p][0] - closed).total_seconds()) < 600]
    if near:
        best, how = max(near, key=lambda p: named(p, number)), "merged as it closed"
    else:
        before = [p for p in pulls if by_pull[p][0] <= closed + datetime.timedelta(minutes=10) and named(p, number)]
        if not before:
            before = [m[3] for m in merges if m[0] <= closed + datetime.timedelta(minutes=10) and named(m[3], number)]
        if not before:
            return (number, "closed", "", "", "", "no merge names it")
        best, how = max(before, key=lambda p: by_pull[p][0]), "the last merge before the closing that names it"
    time, merge, parent, pull = by_pull[best]
    return (number, "closed", str(pull), merge, parent, "%s, %s" % (time.strftime("%d %b %H:%M"), how))


with ThreadPoolExecutor(12) as pool:
    rows = list(pool.map(fix, sorted(int(n) for n in sys.argv[3:])))
with open(sys.argv[2], "w") as out:
    out.write("issue\tstate\tpull\tmerge\tparent\thow\n")
    for row in rows:
        out.write("\t".join(str(x) for x in row) + "\n")
print(len(rows), "reports,", sum(r[1] == "open" for r in rows), "open,", sum(r[2] != "" for r in rows), "with a merge,", len({r[2] for r in rows if r[2]}), "pull requests")
for r in rows:
    if r[1] == "closed" and "as it closed" not in r[5]:
        print(*r)
