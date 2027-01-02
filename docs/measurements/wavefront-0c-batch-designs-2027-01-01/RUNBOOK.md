# The 0C round, step by step

The order: measure whether function bodies are worth a design, collect and refute designs, decide together with the single executable
([buster#7187](https://github.com/buster14a/buster/issues/7187)), and only then build. Each step says when to stop.

| Step | What | Paid by | Effort | At most |
| --- | --- | --- | --- | ---: |
| 1 | Replay of whole functions: done | | | |
| 2 | 12 designs of the whole compiler, then 10 of single stages | API credits, batch | max | $35 with step 3 |
| 3 | Make one design of them, and refute it and its parts | your plan, then batch | max, xhigh | |
| 4 | Two or three experiments | API credits | xhigh | $15 each |
| 5 | Decide, with #7187 | your plan | high | |
| 6 | Build, the part that pays first | API credits | xhigh | $80 |
| 7 | Review, sweep, queue | your plan | xhigh | |

That leaves about $40 of $200 for answers that were cut off and sessions that go on. The credits don't roll over. They pay for the API and for `claude -p`
with a key of the linked Console organization, not for Claude Code's own sessions.

## Where the round stands, 1 January 2027

**No build.** The max session designed the whole compiler with a new lowering of function bodies. It passed its [first kill experiment](design/RESULT-1.md) and failed its
[second](design/RESULT-2.md): operators that its kernels hand back cost 303 cycles each on `sqlite3.c` and 246 on `raddbg_main.c`, where 220 and 115 would end it. With that in the budget
`sqlite3.c` would gain 4% and `raddbg_main.c` lose 3%. A follow-up [offline go/no-go analysis](design/RESULT-3-revised-batch-nogo.md) pinned to `276cd042cc` shows that batching calls and braced initializers also fails to halve RAD handoffs or stay below 15.15 M / 4.00 M cycles (NO-GO — STOP). A front-end pass-elimination [offline go/no-go analysis](design/RESULT-4-frontend-pass-elimination-nogo.md) pinned to `704a076f6e` likewise refutes hitting `-10%` on both `sqlite3.c` and `raddbg_main.c` via eliminating front-end passes or materializations (`-0.25 M` / `-1.06 M` realistic net; `-3.71 M` / `-17.30 M` zero-cost superset ceiling; NO-GO — STOP). A whole-design-space [offline go/no-go analysis](design/RESULT-5-strict-0c-design-space-nogo.md) pinned to `2b8f858eda` audits all five remaining strict-`0C` architectural families beyond `RESULT-3` and `RESULT-4` (`Design W+V`/`W+V+H`, `Design H-Stmt`/function/full-coverage batching, stackless+peephole, representation/interleaving/laziness, and a cleaned 9-stage composite `-1.19/-3.11 M` SQLite and `-8.65/-16.33 M` RAD) after a three-lens audit (`records`, `arithmetic`, `c17`), refuting `-10%` on both corpora across the entire remaining strict-`0C` space (NO-GO — STOP). By step 5's first and third rows: build nothing here, and go on with #7187. The batch of step 2 was never sent.

## The short way

`./go.sh` asks for the API key, tries it for a few cents and, after a yes, starts one session that designs the whole compiler at max effort with the source at
hand, for at most $60 of credits. Its design goes to `design/`. It takes the batch's answers along if there are any, so step 2 may come first or not at all. Then
go on with step 3's reviews, or copy a part to `~/wf-batch/out/design-91.md` for step 4.

## 0. Once

On a machine with the clones of `buster`, `buster-performance` and `llm-memory` side by side, `tailscale ssh` to `benchpress`, and `claude`:

```sh
cd buster-performance && git pull --rebase origin main && cd docs/measurements/wavefront-0c-batch-designs-2027-01-01
export ANTHROPIC_API_KEY=...        # a key of the organization that has the credits
./agent.sh check                    # each line should say ok; a note is fine
./agent.sh ping                     # a few cents
./batch.sh count                    # free
```

Look in the Console after `ping`: the included credits have to go down, not your own balance. If a session stops because it may not run a
command, set `PERMISSION` to another mode of `claude --permission-mode`.

## 1. The replay, first: done on 1 January 2027

[Result](replay/RESULTS.md): not decided by its rule, and the third row holds. Pick body designs that lower instructions and mispredictions together. Those that only
predict better are bounded at 23%, 15% and 12% of a cold `sqlite3.c`, `lnk.c` and `raddbg_main.c`. The design prompt has these numbers. To run it again on a newer
`main`: `./agent.sh replay`.

| It says | Then |
| --- | --- |
| prediction | body designs are worth picking, angles 01, 05, 10 and 31 first |
| work | leave out designs that only improve prediction in bodies (angles 01, 02, 07, 08, 32 and their like) |
| not decided | pick by the bounds above |

## 2. The designs: the whole compiler first

Savings of separate ideas don't add up, and the data that suits one stage can spoil the next. So the first round asks for whole compilers, each built around
another idea, with one budget of instructions, mispredictions, waits and kernel whose rows have to add up.

```sh
./batch.sh whole 1-3 send
./batch.sh fetch                    # again until it has ended, mostly within an hour
```

Look at the cost and at how many answers were cut off. If one of three was, keep max and ask for it again. If all
were, 128,000 tokens are too few at max: send the rest with `EFFORT=xhigh`, and leave the design itself to step 3, which runs at max without that limit. Check once that the credits paid for the batch.

```sh
./batch.sh whole 4-12 send          # then fetch
./batch.sh designs 13,15,16,20,23,25,26,28,29,39 send    # then fetch: single stages that whole designs tend to pass over, and a sceptic's bound
./batch.sh table
```

The other starting points of `prompts/angles.tsv` stay for gaps that the next step finds.

## 3. Combine and refute

In a session on your plan, from this folder. This is where the design is made, so it runs at max and can read the whole compiler and every record:

```sh
claude --model claude-opus-5-6 --effort max --add-dir ~/wf-batch ../../../../buster ../../../../llm-memory -- "$(cat prompts/combine.md)"
```

It writes `design-90.md`, the one design for everything, and `design-91.md` and on, at most five parts that can be tested alone. **Stop** if its honest total for
`sqlite3.c` stays above 40 M cycles and no single part claims 2.4 M (5%): then `prompts/pick.md` picks from the separate designs, if they are worth it.

Then the reviews. Another model can do some of them, which saves batch money: `brief` writes the prompt, and a review that is already in
`~/wf-batch/out` isn't sent again. Astra is the best one for `arithmetic`, above all for 90, whose sum everything rests on.

```sh
./batch.sh brief 90 arithmetic      # optional: hand the file to Astra, save its answer under the name that it prints
./batch.sh refute 90-94 send        # as many as there are
./batch.sh fetch && ./batch.sh table
```

If a review breaks the sum of 90, give it to the same session and let it mend the design before anything is tested. **Stop** if no part is left that no review
calls `fails` with a reason that you believe.

## 4. The experiments

The largest part first, since the others matter less if it falls. One after the other, since they share the 9700X:

```sh
HELPERS="deepseek" ./agent.sh experiment 91
```

After each one, take its measured number into the budget of `design-90.md`. What is designed together is still tested and built in parts: a whole that is
slower tells nobody which part was wrong. The first lowering in separate passes (#4961, M1) was refuted cheaply because its passes were measured outside the engine.

`HELPERS` may name `deepseek`, `neon` and `astra`. They save usage where a session would read much. They don't design, time or judge. By naming Neon you
allow its thread for that session. Leave `HELPERS` out if the minipc is off.

If a session ends at its budget, its `notes.md` in `~/wf-exp/experiment-91` says how far it came:

```sh
./agent.sh resume experiment-91 "Go on from notes.md. Finish step 5 and write the record."
```

## 5. Decide, together with the single executable

In a session on your plan:

```sh
claude --model claude-opus-5-6 --effort high "$(cat prompts/decide.md)"
```

| What passed | Then |
| --- | --- |
| nothing | build nothing, and go on with #7187 |
| a design for the `-O0` walks over bodies alone | build it now; decide step 4 of #7187 with it or after it |
| one for the front end, under 10% | do step 2 of #7187 first, then build it once in the shared front end |
| one for the front end, 10% or more | your decision, before step 2 of #7187 |

## 6. Build

```sh
./agent.sh build 91
```

It works in slices with identical objects, stops after two that miss their prediction, and opens the pull request without timings.

## 7. Land it

On your plan: a review of the pull request by another model (Neon at xhigh, Astra if it is large), then a session with "Run the gate-9700x skill for
pull request N", then the queue. Time it against the `main` of that day, not against the pack's numbers.

## At any time

```sh
./agent.sh spent; ./batch.sh spent
git -C ../../../../buster worktree remove ~/wf-exp/experiment-91/buster    # when a session's folder isn't needed any more
```
