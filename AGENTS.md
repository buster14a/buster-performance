# buster-performance

Measurement records for [buster14a/buster](https://github.com/buster14a/buster);
its `AGENTS.md` has the rules for what goes here.

Push straight to `main`; do not open pull requests here. The owner wants records
on `main` without merging anything by hand:

```sh
git fetch origin main
git rebase origin/main
git push origin HEAD:main
```

If the push loses a race with another session, fetch, rebase and push again.
Never force-push `main`. The qualification workflows run on pushes to `main`;
check them after pushing and fix a failure with a new commit.

## Size limits

Every session downloads the whole tree of `main` (4.1 GB in 264,000 files on 2026-12-06; its resume fetch took 64 s),
so each byte here costs every session. A file a push adds or changes stays under 10 MB, and a record under
`docs/measurements/` under 50 MB in all; the `Size limits` workflow checks each push to `main`
(`.github/scripts/check-sizes.sh`). Keep what a reader needs to check the result: summaries, tables, receipts, scripts
and hashes. Leave out build trees, binaries, full perf data and archives of whole directories; record their SHA-256 and
the command that makes them instead, and compress big logs (`xz -9`). The records in `.github/size-exceptions.txt`
were larger before the limit; add one there only with a reason it cannot be trimmed.
