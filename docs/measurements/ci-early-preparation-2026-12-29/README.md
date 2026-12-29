# The tool preparation starts with the run (buster#6904)

`early.py` takes the last 30 successful runs of each event from the API and moves the preparation to the start of each: the gates' jobs would be
created 22 s earlier on pull requests (41 instead of 61 s) and 23 s earlier in the merge queue (38 instead of 61 s), at the median.

`paths.py`, run in a checkout of buster, evaluates the conditions and inputs of `test`, `fuzz`, `wavefront`, `hosts` and `prepare-zen5` in `9700x.yml` as they are on
`origin/main` and in the checkout, for five events and every outcome of the jobs that they need: 1,280 cases.

- `paths.txt`: the version with `prepare-early` for pull requests and candidates alone. No job runs otherwise or gets other inputs.
- `paths-first.txt`: the first version (`first.yml`), which prepared on every run. 24 cases differ, all of them `prepare-zen5` in a dispatched run
  that would have skipped the preparation.

It evaluates the expressions with a small translation to Python, which knows no more of GitHub's rules than these conditions use.
