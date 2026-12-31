#!/usr/bin/env python3
"""fetch-issues.py OUT.json: every issue of buster14a/buster created since 17 December 2026, without pull requests, as GitHub's API gives
it (number, title, body, state, times). Needs gh with access to the repository."""
import json
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

SINCE = "2026-12-17"


def page(number):
    path = "repos/buster14a/buster/issues?state=all&per_page=100&sort=created&direction=desc&page=%d" % number
    return json.loads(subprocess.run(["gh", "api", path], capture_output=True, text=True, check=True).stdout)


issues = []
first = 1
while True:
    with ThreadPoolExecutor(16) as pool:
        pages = list(pool.map(page, range(first, first + 16)))
    items = [item for p in pages for item in p]
    issues += [i for i in items if "pull_request" not in i and i["created_at"][:10] >= SINCE]
    if not items or items[-1]["created_at"][:10] < SINCE:
        break
    first += 16
keep = ("number", "title", "body", "state", "state_reason", "created_at", "closed_at")
json.dump([{k: i.get(k) for k in keep} for i in sorted(issues, key=lambda i: i["number"])], open(sys.argv[1], "w"), indent=1)
print(len(issues), "issues, newest", max(i["created_at"] for i in issues))
