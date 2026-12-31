#!/usr/bin/env python3
"""defects.py RESULTS...: joins the runs of run-programs.py into development/results.tsv, and makes development/defects.tsv from them,
fixes.tsv (the merge that a report's fix came with), reading.tsv (my reading: the axis that was missing, and how many factors it takes)
and the scripts' own first lines.

The IDs are in ids.tsv: given once, in the order of the reports' numbers, one for each cause that has a program of its own (6732a, 6732b).
A cause that is found later gets the next free number there."""
import collections
import datetime
import os
import pathlib
import re
import subprocess
import sys

here = pathlib.Path(__file__).resolve().parent.parent / "development"
MAIN = ["07992c42", "703deb72", "a59d6f22", "00bf3038"]
DATES = {"07992c42": "23 Dec", "703deb72": "27 Dec", "a59d6f22": "29 Dec", "00bf3038": "31 Dec"}
WORST = {"right": 0, "unsure": 1, "wrong": 2}


def table(path):
    lines = path.read_text().splitlines()
    head = lines[0].split("\t")
    return [dict(zip(head, line.split("\t"))) for line in lines[1:]]


rows = {}
for name in sys.argv[1:]:
    for r in table(pathlib.Path(name)):
        rows[(r["issue"], r["on"], r["revision"])] = r
ordered = [rows[k] for k in sorted(rows, key=lambda k: (int(re.match(r"\d+", k[0]).group(0)), k[0], k[1], MAIN.index(k[2]) if k[2] in MAIN else 9))]
(here / "results.tsv").write_text("issue\ton\trevision\tverdict\tsaw\n" + "\n".join("\t".join(r[c] for c in ("issue", "on", "revision", "verdict", "saw")) for r in ordered) + "\n")

fixes = {r["issue"]: r for r in table(here / "fixes.tsv")}
introduced = {r["program"]: r for r in table(here / "introduced.tsv")}


def git(*arguments):
    return subprocess.run(["git", "-C", os.environ.get("BUSTER", "/home/user/buster")] + list(arguments), capture_output=True, text=True)


def contains(rev, merge):
    return git("merge-base", "--is-ancestor", merge, rev).returncode == 0


def when(merge):
    return datetime.datetime.fromisoformat(git("log", "-1", "--format=%cI", merge).stdout.strip())


reading = {r["report"]: r for r in table(here / "reading.tsv")}
scripts = {p.stem: p.read_text() for p in (here / "programs").glob("*.sh")}
ids = table(here / "ids.tsv")

out = ["id\treport\tstatus\tkind\taffected\t23 Dec\t27 Dec\t29 Dec\t31 Dec\telsewhere\tfix\tmerge\tfits\tcame to main\thours on main\taxis\tfactors\twhat"]
tally = collections.Counter()
for identity in ids:
    stem = identity["program"]
    for report in [re.match(r"\d+", stem).group(0)]:
        mine = [r for r in ordered if r["issue"] == stem]
        states = []
        for rev in MAIN:
            got = [r["verdict"] for r in mine if r["revision"] == rev]
            states.append(max(got, key=WORST.get) if got else "not run")
        other = sorted({r["revision"] for r in mine if r["revision"] not in MAIN and r["verdict"] == "wrong"})
        affected = sorted({r["on"] for r in mine if r["verdict"] == "wrong"})
        fix = fixes.get(stem, fixes[report])
        came = introduced.get(stem, {})
        since = "before 23 Dec" if states[0] == "wrong" else "#%s, %s" % (came["pull"], came["when"][:16]) if came.get("pull") else "27 to 29 Dec" if came else "not known"
        hours = "%.1f" % ((when(fix["merge"]) - when(came["merge"])).total_seconds() / 3600) if came.get("merge") and fix["merge"] else ""
        # A merge that was only read off the report has to lie between the last wrong revision and the first right one behind it.
        fits = ""
        if fix["merge"]:
            fits = "yes" if all(contains(r, fix["merge"]) == (s == "right") for r, s in zip(MAIN, states) if s == "wrong" or (s == "right" and "wrong" in states[: MAIN.index(r)])) else "NO"
        open_ = fix["state"] == "open" and not fix["merge"]
        shown = "wrong" in states or bool(other)
        status = "no program that shows it" if not shown else "provisional" if open_ or not fix["merge"] else "confirmed"
        what = re.search(r"^# what: (.*)$", scripts.get(stem, "# what: no script"), re.M).group(1)
        kind = "linker" if reading[report]["axis"].startswith("linker") else "compiler"
        tally[(kind, status)] += 1
        out.append("\t".join([identity["id"], stem, status, kind, " ".join(affected)] + states + [" ".join(other), fix["pull"], fix["merge"], fits, since, hours, reading[report]["axis"], reading[report]["factors"], what]))
(here / "defects.tsv").write_text("\n".join(out) + "\n")
for key, n in sorted(tally.items()):
    print(*key, n)
