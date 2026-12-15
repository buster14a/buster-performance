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

Every session clones `main` when it starts, so each byte here costs every session: on 2026-12-15 main's tree was
4.1 GB in 295,000 files, its 1.9 GB of mostly `.gz`/`.xz` logs took 4.5 of a cloud session's 5.5 startup minutes, and
its 2,461 files of 64 KiB or more (pack size) were removed from the tree, and from main's last 50 commits by a
rewrite. The branch `claude/trusting-pasteur-9rsy13` keeps main's history from before the rewrite (tip `4a291350d`),
with every commit that records' `ARCHIVED.tsv` files and buster's links name: don't delete it. A local commit made on
that old history goes onto main with `git rebase --onto origin/main 4a291350d`, never a plain rebase, which would
replay the old commits and bring the files back. A file a
push adds or changes stays under 1 MB, an already-compressed one (`.gz`, `.xz`, `.zst`, `.zip`, `.npz`, images) under
64 KiB, and a record under `docs/measurements/` under 50 MB in all; the `Size limits` workflow checks each push to
`main` (`.github/scripts/check-sizes.sh`). Keep on main what a reader needs to check the result: summaries, tables,
receipts, scripts and hashes. Commit bigger raw evidence, then remove it in the next commit with `archive.sh`, which
lists it in the record's `ARCHIVED.tsv` with the commit that holds it and the commands to get it back; push both
commits together, and it leaves sessions' 50-commit clones once it ages out of them:

```sh
git commit -m "..."
.github/scripts/archive.sh docs/measurements/RECORD/big.log.xz ...
git commit -m "Archive RECORD's raw logs" && git push origin HEAD:main
```

Leave out build trees, binaries, full perf data and archives of whole directories altogether; record their SHA-256 and
the command that makes them instead. The records in `.github/size-exceptions.txt` were larger before the limit; add one
there only with a reason it cannot be trimmed.
