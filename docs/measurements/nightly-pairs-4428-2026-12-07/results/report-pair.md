## Nightly main measurements: cycle 2026-12-09

Mode: **dry run (nothing dispatched)**. Europe/Madrid time 08:30 CET, after the window (02:00 to 08:00).

Snapshot: `a6babab21df2f3f190c7e9f119bebfdeaa607996`, pinned earlier this cycle, the newest of 2190 first-parent states in scope, from `a98b996eee47`, the epoch: the main commit that added the nightly worker. The 0 first-parent states of the last fortnight before it are out of scope: their workflow can't run as a nightly worker, and their coverage is what their pushes and the old daily run measured.
This cycle's comprehensive run measures `a6babab21df2f3f190c7e9f119bebfdeaa607996`, the snapshot.

**Full snapshot measurement**: **complete**. Target: `a6babab21df2f3f190c7e9f119bebfdeaa607996` (pinned snapshot). Latest observed attempt: [run 99000000003, attempt 1](https://github.com/buster14a/buster/actions/runs/99000000003/attempts/1). Recorded coverage: `full`; hardware: `admit`. Paired with `d33112448b4f83bd451a0db5b1c1ccf570276573`.
Snapshot admission records this cycle, including earlier attempts: 0 failed or blocked, 0 interrupted.

| Status | States |
| --- | ---: |
| not-required | 94 |
| complete | 525 |
| covered | 15 |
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
| legacy | 1556 |

Covered by a snapshot pair that recorded no moves, or by a moved pair's probes, and counted with the measured states: 15. Complete by a pull request's reused measurement: 0. This cycle: 1 hardware runs selected, 1 completed, 0 failed or blocked, 0 deferred; 0 hosted preparations.
Carried over: nothing retryable.
Legacy: 1556 code states at or before `d33112448b4f`, the first snapshot pair's base, that no run measured; they are counted here, not retried and not outstanding, since the pairs measure every state after it.
Outstanding code coverage: none.
Capacity: 2.4 enumerated code states a day arrived; 23.4 newly measured or covered states per closed calendar cycle (17 arrivals, 164 first completions, 7 cycles, 2026-12-03 through 2026-12-09 inclusive). Zero-admission dates are included.
Arrival interval: [1796194800, 1796799600) Unix seconds, 08:00 Madrid before the first cycle through 08:00 of the last, from main enumerated through `a6babab21df2f3f190c7e9f119bebfdeaa607996`, including states after the pin. First completions concern the pinned scope and use the request's cycle date; a snapshot pair's run first completes every state it covers; repeated measurements and coverage first gained outside nightly admissions do not add capacity.
The arrivals leave out 263 legacy code states committed in that interval: no cycle measures them.

Merge queue: 1260 states since `a6ba875e9d5a`, the first a candidate's run tested; 1 without a passing candidate's run of their own commit (coverage gaps: their correctness is the nightly's alone): `a6babab21df2`

### Evidence

- `a6babab21df2` complete: https://github.com/buster14a/buster/actions/runs/99000000003
- `69ab313719c1` covered: https://github.com/buster14a/buster/actions/runs/99000000003
- `db193fc2ed19` covered: https://github.com/buster14a/buster/actions/runs/99000000003
- `615ae0d02e1a` covered: https://github.com/buster14a/buster/actions/runs/99000000003
- `2de30522b0bd` covered: https://github.com/buster14a/buster/actions/runs/99000000003
- `b07369eb9663` covered: https://github.com/buster14a/buster/actions/runs/99000000003
- `c382106b0fd4` covered: https://github.com/buster14a/buster/actions/runs/99000000003
- `8f710dd5d615` covered: https://github.com/buster14a/buster/actions/runs/99000000003
- `c94cbd7a5eca` covered: https://github.com/buster14a/buster/actions/runs/99000000003
- `fa5b7c288874` covered: https://github.com/buster14a/buster/actions/runs/99000000003
- `79df7aabdfdf` covered: https://github.com/buster14a/buster/actions/runs/99000000003
- `67665700d424` covered: https://github.com/buster14a/buster/actions/runs/99000000003
- `a722eba2b474` covered: https://github.com/buster14a/buster/actions/runs/99000000003
- `6cf2b93f2227` covered: https://github.com/buster14a/buster/actions/runs/99000000003
- `bf2c2ecb2e79` covered: https://github.com/buster14a/buster/actions/runs/99000000003
- `a3780dc837df` covered: https://github.com/buster14a/buster/actions/runs/99000000003
- `d33112448b4f` complete: https://github.com/buster14a/buster/actions/runs/99000000001
- `ecfef4b6a1a3` complete: https://github.com/buster14a/buster/actions/runs/46550395145
- `16ed0534fa45` complete: https://github.com/buster14a/buster/actions/runs/45092455320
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

### Remaining, oldest first

- none
