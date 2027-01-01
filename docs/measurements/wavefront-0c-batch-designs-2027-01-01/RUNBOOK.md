# The 0C round, step by step

The order: measure whether function bodies are worth a design, collect and refute designs, decide together with the single executable
([buster#7187](https://github.com/buster14a/buster/issues/7187)), and only then build. Each step says when to stop.

| Step | What | Paid by | Effort | At most |
| --- | --- | --- | --- | ---: |
| 1 | Replay of whole functions: done | | | |
| 2 | 40 designs | API credits, batch | max | $35 with step 3 |
| 3 | Pick eight and refute them | your plan, then batch | high, xhigh | |
| 4 | Two or three experiments | API credits | xhigh | $15 each |
| 5 | Decide, with #7187 | your plan | high | |
| 6 | Build one design | API credits | xhigh | $80 |
| 7 | Review, sweep, queue | your plan | xhigh | |

That leaves about $40 of $200 for answers that were cut off and sessions that go on. The credits don't roll over. They pay for the API and for `claude -p`
with a key of the linked Console organization, not for Claude Code's own sessions.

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

## 2. The designs

```sh
./batch.sh designs 1-4 send
./batch.sh fetch                    # again until it has ended, mostly within an hour
```

Look at the cost and at how many answers were cut off. If any were, `export EFFORT=xhigh` for the rest. Check once that the credits paid for the batch.

```sh
./batch.sh designs 5-16 send        # fetch, then 17-28, fetch, then 29-40, fetch
./batch.sh table
```

**Stop** if no design claims 2.4 M cycles (5%) on `sqlite3.c` with arithmetic that holds.

## 3. Pick and refute

In a session on your plan:

```sh
cd ~/wf-batch/out && claude --model claude-opus-5-6 --effort high "$(cat ~/PATH/TO/RECORD/prompts/pick.md)"
```

Then the reviews. Another model can do some of them, which saves batch money: `brief` writes the prompt, and a review that is already in
`~/wf-batch/out` isn't sent again. Astra is the best one for `arithmetic`.

```sh
./batch.sh brief 07 arithmetic      # optional: hand the file to Astra, save its answer under the name that it prints
./batch.sh refute 3,7,12,18,21,26,30,38 send
./batch.sh fetch && ./batch.sh table
```

Take the two or three that no review says `fails` with a reason that you believe. **Stop** if none is left.

## 4. The experiments

One after the other, since they share the 9700X:

```sh
HELPERS="deepseek" ./agent.sh experiment 07
```

`HELPERS` may name `deepseek`, `neon` and `astra`. They save usage where a session would read much. They don't design, time or judge. By naming Neon you
allow its thread for that session. Leave `HELPERS` out if the minipc is off.

If a session ends at its budget, its `notes.md` in `~/wf-exp/experiment-07` says how far it came:

```sh
./agent.sh resume experiment-07 "Go on from notes.md. Finish step 5 and write the record."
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
./agent.sh build 07
```

It works in slices with identical objects, stops after two that miss their prediction, and opens the pull request without timings.

## 7. Land it

On your plan: a review of the pull request by another model (Neon at xhigh, Astra if it is large), then a session with "Run the gate-9700x skill for
pull request N", then the queue. Time it against the `main` of that day, not against the pack's numbers.

## At any time

```sh
./agent.sh spent; ./batch.sh spent
git -C ../../../../buster worktree remove ~/wf-exp/experiment-07/buster    # when a session's folder isn't needed any more
```
