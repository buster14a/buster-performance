# Archive provenance

These archives preserve the retained inputs for the November 30, 2026 follow-up
to [buster #1439](https://github.com/buster14a/buster/issues/1439). They were
packaged from the production audit, observer diagnosis, and capacity replay
snapshots supplied by the session. The surrounding report supplies the
interpretation; the archives retain the evidence needed to inspect it.

## Contents and provenance

| Archive | Root directory | Bytes | Files, including internal manifest |
| --- | --- | ---: | ---: |
| `production-evidence.tar.xz` | `production/` | 4,631,084 | 102 |
| `observer-evidence.tar.xz` | `observer/` | 7,337,104 | 51 |
| `capacity-inputs.tar.xz` | `capacity/` | 816,164 | 56 |

**Production.** The ledger and four dated reports are frozen at
[buster-performance commit 196179c540e6f6f6293f7900f3de0958c05393a6](https://github.com/buster14a/buster-performance/commit/196179c540e6f6f6293f7900f3de0958c05393a6).
The archive retains their source identities, GitHub run/job responses, 39 job
logs, and derived interval summaries. `production/sources.json` and
`production/findings.md` identify exact sources and evidence limits. The
November 28 unavailable job log remains represented by its failure receipt.

The production audit had locally encoded each log as gzip to reduce scratch
usage. Those 39 local wrappers were decoded before solid compression. Every
decoded log was compared byte for byte with decompression of the original
wrapper, and the original wrapper's SHA-256 was checked again.
`production/gzip-decoding.tsv` maps original wrapper paths and hashes to the
decoded log paths and hashes. The original captured-file manifest was verified
before decoding; its SHA-256 was
`535f208e43b81014a608d2f6704f19c3070b22ed1c4ff40ac95b80965101bf5d`.
The archive contains a replacement manifest for its actual retained files.
Log text was not rewritten.

**Observer.** The original
[`nightly-observe-46334136235-1.zip` artifact](https://github.com/buster14a/buster/actions/runs/46334136235)
and three original supplementary coverage ZIPs retain their original bytes.
Their SHA-256 values match the retained GitHub artifact metadata.
Supplemental reads remain explicitly separated under `observer/supplement/`.
The archive also retains baseline source, repaired collector/fixture source,
offline replay scripts, regression logs, and baseline/corrected replay outputs.
Generated binaries, duplicate extracted working directories, and reconstructed
ZIP envelopes are omitted; the replay scripts reconstruct working inputs from
the original ZIP and explicit supplements. See the retained findings and
supplement README for the distinction between historical production evidence,
later reads, and diagnostic replay.

**Capacity.** The archive retains all 1,752 reconstructed first-parent states
from `a98b996eee47442e8298b8a8a96be3a0b876f962` through
`a52f71bc1f09ade27570233b019b3da4b9c7df77`, source blob identities, 21 worker
source blobs and decoded worker windows, the collection script/log, and
baseline/corrected plans and reports. All 21 source filenames were verified
against the Git blob identities of their contents. Generated compiler binaries
are omitted. The replay's frozen ledger is in the production archive.

## Format and verification

Every archive has one named root directory and an internal `SHA256SUMS`
covering all regular files except the manifest itself. Each root also contains
`ARCHIVE-FORMAT.md`. Packaging uses GNU tar 1.35 and XZ Utils 5.8.1:

```sh
tar --format=gnu --sort=name --mtime='2026-11-30 00:00:00 UTC' \
    --owner=0 --group=0 --numeric-owner -c -C STAGING ROOT \
    | xz -T1 -6 > ARCHIVE.tar.xz
```

Member timestamp and owner/group metadata are normalized; evidence bytes and
timestamps within evidence remain unchanged. No archive contains generated ELF
binaries. Every finished archive was independently extracted, its manifest
checked, and its complete extracted file set and bytes compared with staging.
For example:

```sh
tar -xJf production-evidence.tar.xz
(cd production && sha256sum --check SHA256SUMS)
```

Use the equivalent archive/root names for observer and capacity.
`archives.json` records each archive's size, SHA-256, Git blob identity,
internal manifest digest, and verification details.

## Git object storage

The three archives were uploaded with GitHub's `create_blob` API to
`buster14a/buster-performance` using base64 encoding. Each returned SHA equals
the result of local `git hash-object` for the corresponding complete archive:

| Archive | Verified Git blob SHA |
| --- | --- |
| `production-evidence.tar.xz` | `75a1e594d9147036d20ee549dcf73bc5b3be9f12` |
| `observer-evidence.tar.xz` | `02b4dcb0bca721007fbabcd06677302d1255c8e2` |
| `capacity-inputs.tar.xz` | `fb238f48830331b83188c0d68dcec1a559b2f39d` |

This packaging task created only unreferenced blob objects for the session's
evidence commit. It did not create or alter commits, trees, branches, tags,
or other references. The archives were not split.

