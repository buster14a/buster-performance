# Shared lexer readiness for buster#7187

[Standalone token check and replay](token/README.md) · [Earlier experiment](../shared-lexer-7187-2027-01-01/RESULTS.md) · [Placement-matched control](../shared-lexer-7187-2027-01-01/MATCHED.md)

The independent token check detects a lost separator even when the two Buster modes agree. G1 and G2 on [#5715](https://github.com/buster14a/buster/issues/5715) are pending. The prototype is separate from Buster.

The [performance follow-up](https://github.com/buster14a/buster/issues/7187#issuecomment-8280627090) is in progress. The two clean builds matched all 16 published packed and paired executable hashes. The startup comparison on the 9700X comes first. This checkpoint grants no performance clearance. All compiler changes stay disposable.
