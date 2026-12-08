## Nightly main measurements: cycle 2026-12-09

Mode: **dry run (nothing dispatched)**. Europe/Madrid time 08:30 CET, after the window (02:00 to 08:00).

Snapshot: `4c15876a24b51b72ce8ba8fca7db4d49cc03a0f9`, pinned earlier this cycle, the newest of 2198 first-parent states in scope, from `a98b996eee47`, the epoch: the main commit that added the nightly worker. The 0 first-parent states of the last fortnight before it are out of scope: their workflow can't run as a nightly worker, and their coverage is what their pushes and the old daily run measured.
This cycle's comprehensive run measures `4c15876a24b51b72ce8ba8fca7db4d49cc03a0f9`, the snapshot.

**Full snapshot measurement**: **complete**. Target: `4c15876a24b51b72ce8ba8fca7db4d49cc03a0f9` (pinned snapshot). Latest observed attempt: [run 99000000003, attempt 1](https://github.com/buster14a/buster/actions/runs/99000000003/attempts/1). Recorded coverage: `full`; hardware: `admit`. Paired with `ff2b52faafdf7fe7c80a7fedf858afabfb7cf741`.
Snapshot admission records this cycle, including earlier attempts: 0 failed or blocked, 0 interrupted.

| Status | States |
| --- | ---: |
| not-required | 94 |
| complete | 537 |
| covered | 0 |
| moved | 0 |
| in-flight | 0 |
| blocked-native | 0 |
| blocked-hosted | 0 |
| failed | 0 |
| ready | 0 |
| preparing | 0 |
| needs-preparation | 0 |
| awaiting-pair | 0 |
| bisecting | 0 |
| legacy | 1567 |

Covered by a snapshot pair that recorded no moves, or by a moved pair's probes, and counted with the measured states: 0. Complete by a pull request's reused measurement: 0. This cycle: 1 hardware runs selected, 1 completed, 0 failed or blocked, 0 deferred; 0 hosted preparations.
Carried over: nothing retryable.
Legacy: 1567 code states at or before `ff2b52faafdf`, the first snapshot pair's base, that no run measured; they are counted here, not retried and not outstanding, since the pairs measure every state after it.
Outstanding code coverage: none.
Capacity: 0.1 enumerated code states a day arrived; 23.0 newly measured or covered states per closed calendar cycle (1 arrivals, 161 first completions, 7 cycles, 2026-12-03 through 2026-12-09 inclusive). Zero-admission dates are included.
Arrival interval: [1796194800, 1796799600) Unix seconds, 08:00 Madrid before the first cycle through 08:00 of the last, from main enumerated through `4c15876a24b51b72ce8ba8fca7db4d49cc03a0f9`, including states after the pin. First completions concern the pinned scope and use the request's cycle date; a snapshot pair's run first completes every state it covers; repeated measurements and coverage first gained outside nightly admissions do not add capacity.
The arrivals leave out 287 legacy code states committed in that interval: no cycle measures them.

Merge queue: 1268 states since `a6ba875e9d5a`, the first a candidate's run tested; 0 without a passing candidate's run of their own commit.

### Evidence

- `4c15876a24b5` complete: https://github.com/buster14a/buster/actions/runs/99000000003
- `ecfef4b6a1a3` complete: https://github.com/buster14a/buster/actions/runs/46550395145
- `16ed0534fa45` complete: https://github.com/buster14a/buster/actions/runs/45092455320
- `937017acab18` complete: https://github.com/buster14a/buster/actions/runs/47979315542
- `f7102034b5b6` complete: https://github.com/buster14a/buster/actions/runs/47978337012
- `13519896d0af` complete: https://github.com/buster14a/buster/actions/runs/47976716183
- `894da5c50d7f` complete: https://github.com/buster14a/buster/actions/runs/47975634789
- `f86aaebe0ff6` complete: https://github.com/buster14a/buster/actions/runs/47974651918
- `0dfffd374685` complete: https://github.com/buster14a/buster/actions/runs/47973811555
- `151908e06777` complete: https://github.com/buster14a/buster/actions/runs/47972755152
- `c3cf49ce2e51` complete: https://github.com/buster14a/buster/actions/runs/47971739919
- `b20ba323ac0f` complete: https://github.com/buster14a/buster/actions/runs/47970928301
- `caded1ff5eb2` complete: https://github.com/buster14a/buster/actions/runs/47969753791
- `3c0ec6e2ee97` complete: https://github.com/buster14a/buster/actions/runs/47968945317
- `88c16ce542a7` complete: https://github.com/buster14a/buster/actions/runs/47968138912
- `f377e4e46c78` complete: https://github.com/buster14a/buster/actions/runs/47966950843
- `ca23e285660c` complete: https://github.com/buster14a/buster/actions/runs/47764455261
- `9cfb47c600c7` complete: https://github.com/buster14a/buster/actions/runs/47763600965
- `6595c52a9f24` complete: https://github.com/buster14a/buster/actions/runs/47762829702
- `363f3dd89108` complete: https://github.com/buster14a/buster/actions/runs/47761686868
- `bc79aa2453ba` complete: https://github.com/buster14a/buster/actions/runs/47760802245
- `d7e2db2a86bd` complete: https://github.com/buster14a/buster/actions/runs/47759564826
- `14732b1ddf44` complete: https://github.com/buster14a/buster/actions/runs/47758532396
- `4874b2a90aeb` complete: https://github.com/buster14a/buster/actions/runs/47752908389
- `2b52066a7517` complete: https://github.com/buster14a/buster/actions/runs/47751969718
- `aa2a6f5ed5a2` complete: https://github.com/buster14a/buster/actions/runs/47750890273
- `ef3d3769aa40` complete: https://github.com/buster14a/buster/actions/runs/47749851518
- `81ea02d775f0` complete: https://github.com/buster14a/buster/actions/runs/47748783288
- `9a2cd4b80023` complete: https://github.com/buster14a/buster/actions/runs/47748076459
- `2e4eb0036803` complete: https://github.com/buster14a/buster/actions/runs/47747106476
- `44a308708c08` complete: https://github.com/buster14a/buster/actions/runs/47746298628
- `8cd0dd30709a` complete: https://github.com/buster14a/buster/actions/runs/47745266257
- `0a408b6a394b` complete: https://github.com/buster14a/buster/actions/runs/47744325628
- `e20c6ff98e3a` complete: https://github.com/buster14a/buster/actions/runs/47743297727
- `f1fcdf2a014d` complete: https://github.com/buster14a/buster/actions/runs/47742393994
- `610b32c3ef61` complete: https://github.com/buster14a/buster/actions/runs/47741406109
- `db9efba72f37` complete: https://github.com/buster14a/buster/actions/runs/47740346004
- `d541430bf1ff` complete: https://github.com/buster14a/buster/actions/runs/47739356522
- `40ae34f9d77a` complete: https://github.com/buster14a/buster/actions/runs/47738273795
- `63a709e0d4a6` complete: https://github.com/buster14a/buster/actions/runs/47737512489

### Remaining, oldest first

- none
