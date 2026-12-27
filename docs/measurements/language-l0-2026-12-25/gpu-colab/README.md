# Colab as the GPU for buster#6439: set-up and smoke test

**State on 2026-12-27: the smoke test passes on a Colab A100 from the browser** ([output](a100-2026-12-27.txt)) **and on a T4 through
`colab-gpu`.** The G4, the L4 and the A100 don't start from the CLI, see below, and the browser had no G4 the one time it was tried. So the
RTX PRO 6000 and its rate are untested. This is set-up only. The experiment of
[buster#6439](https://github.com/buster14a/buster/issues/6439) needs step 6's speed gate, step 8's measured eight cores
and David's go, and steps 2 to 8 of [buster#6430](https://github.com/buster14a/buster/issues/6430) are all open.

## What is checked

| Check | Result |
| --- | --- |
| `kernel.c` to PTX with buster's clang 23.1.8, for `sm_75` (every GPU of Colab) and `sm_120` (Blackwell) | compiles |
| NVIDIA's `ptxas` 13.5.79 on the `sm_75` PTX for the T4, A100, L4, H100 and G4, and on the `sm_120` PTX | accepts all |
| `smoke.c` against a stand-in for `libcuda` that runs the kernel's C on the CPU | passes; a failed `cuInit`, a wrong byte in a copy and a wrong mask each make it fail |
| `run.sh` against a stand-in for `colab` | releases the VM after a pass, a failed run and a failed allocation; refuses a low balance and an account with a VM up |
| `smoke.ipynb` on a Colab A100 | **passes:** 100 MiB equal after both copies, and 0 of 1,638,400 masks wrong. 11.06 GB/s to the card, 13.17 GB/s back, one copy each. The first try failed with error 218, because its PTX was for `sm_90` |
| `colab-gpu` on the real service | **passes** on a T4. The first version reported a job that ended with 7 as 0, because the CLI's 0.8.0 does; the status now comes from a file |
| A G4; `run.sh` on the real service | **not run** |

## What Google says, and what others report

| Question | Answer | Source |
| --- | --- | --- |
| Units a month | 2,000 for AI Ultra 20x, 1,000 for 5x | [Google's plans page](https://one.google.com/about/google-ai-plans/) |
| Who gets them | the manager of the Google One plan, 18 or older, not on a trial | [Google One help](https://support.google.com/googleone/answer/16286513) |
| Longest run | "in general" 12 hours. Pro+ runs code for up to 24. Ultra has "longer background execution", without a number | [Colab FAQ](https://research.google.com/colaboratory/faq.html), Google One help |
| Idle timeout, GPU types, quotas | vary, and Google doesn't publish them. No GPU is guaranteed on any plan | Colab FAQ |
| SSH and use without the notebook | not allowed on runtimes free of charge; a paid plan with a positive balance lifts that | Colab FAQ |
| Units per hour | Google publishes none. Users report 8.9 to 12.35 for the G4, rising since October | [Fastero](https://fastero.com/blog/colab-compute-units), third party |
| Rollover | 90 days, by third parties. No page of Google's that could be read without signing in says so | third party |

**Hours that 2,000 units would cover on a G4** (the RTX PRO 6000 Blackwell), from the reported rates: **about 160 at 12.35 units
an hour, 180 at 11.2, 225 at 8.9.** Plan with 160. The real figure is the balance divided by the rate that `run.sh` prints. A smoke
test of 5 minutes costs about 1 unit.

**Measured on the account,** 2026-12-27, from *View resources* with one session up:

| | |
| --- | --- |
| Balance | 2,538.29 units |
| Rate with the A100 up | about 9.59 units an hour |
| A100 hours | about 265 from the balance, 208 from a month's 2,000 units |
| G4 hours from the balance, at the reported rates | about 205 at 12.35, 285 at 8.9. **Its rate on this account isn't measured** |
| The VM | A100-SXM4-40GB, MIG disabled, 400 W, PCIe 4.0 x16, driver 580.82.07, 12 CPUs, 83 GiB, glibc 2.39, nvcc 13.0.88 |

## The smoke test

It copies 100 MiB to the card, finds the newlines of each 64 bytes there, copies the input and the masks back and compares every
byte with the CPU's. The copy rates it prints are a sanity check, one copy each, and no result for #6439.

**In the browser,** without giving a session any access: open
[`smoke.ipynb`](https://colab.research.google.com/github/buster14a/buster-performance/blob/main/docs/measurements/language-l0-2026-12-25/gpu-colab/smoke.ipynb),
check that the runtime type is G4, and run all. *Runtime > View resources* has the balance and the units per hour. The last
cell releases the VM.

**From a terminal,** with [Google's Colab CLI](https://github.com/googlecolab/google-colab-cli) (Linux or macOS, checked with 0.8.1).
The sign-in is David's to do, once on a machine:

```sh
uv tool install google-colab-cli==0.8.1
gcloud auth application-default login --scopes=openid,https://www.googleapis.com/auth/cloud-platform,https://www.googleapis.com/auth/userinfo.email,https://www.googleapis.com/auth/colaboratory
colab --auth=adc usage     # the balance; starts nothing
./run.sh G4 adc            # needs clang 23
```

- **The sign-in is broad.** `gcloud` insists on `cloud-platform`, which reaches every Google Cloud project of the account, and the
  token stays in `~/.config/gcloud` for whoever can read that home. `gcloud auth application-default revoke` ends it.
- **`run.sh G4 oauth2`** uses the CLI's own sign-in instead. That needs a system keyring; without one it asks on every command.
- **The VM costs units until it is released,** idle or not. `run.sh` releases it on every way out but `kill -9` or a lost machine.
  After one of those: `colab sessions`, then `colab stop -s buster-smoke`.
- **The browser falls back to another GPU** if no G4 is free, with only a notice in the corner, and that VM costs units too. The CLI is
  expected to refuse instead (from its source, not tried). Check the card's name in the output either way. `./run.sh L4` tests the toolchain
  for less.
- **A full card** shows about 96 GB and MIG disabled or not available in the first lines of the output. Less memory, or a MIG
  device in `nvidia-smi -L`, is a slice.

## For agents: `colab-gpu` on the minipc

[`colab-gpu`](colab-gpu) runs one bounded job with a sign-in that stays on the minipc. Its first version ran the smoke test on a T4 in
14 seconds, at 1.32 units an hour: 100 MiB equal both ways, 8.72 GB/s to the card and 13.10 GB/s back, one copy each. The present version
passed it again on a T4 and reported a job that ended with 7 as 7. The release of a VM that starts after an error, the limits below, a
lost connection and a killed job are checked against a stand-in for `colab` only.

**The CLI doesn't get the faster GPUs at the moment.** One try each for G4, L4 and A100 ended in "Service Unavailable" after the CLI's
four attempts, and left no VM and no charge. The browser had given an A100 an hour before. Users report the same in the CLI's
issues 282, 292 and 398: Google's front end ends the request after 30 seconds, a T4 starts sooner, and the browser waits. In 398 the VM
started all the same and went on costing units, so `colab-gpu` looks for one for a minute after such an error and releases it. A
VM with that GPU that David opens in the browser within that minute would be released too. Until Google mends this, the browser is the way to the G4.

David set it up once, in a terminal on the minipc. On Arch, the AUR's `google-colab-cli` with `python-keyring` and `python-keyrings-alt` does instead
of the first command. 0.8.0 needs every box on Google's consent page ticked; 0.8.1 takes a part of them. With `uv`:

```sh
uv tool install google-colab-cli==0.8.1 --with keyrings.alt
```

```sh
curl -fsSL https://raw.githubusercontent.com/buster14a/buster-performance/main/docs/measurements/language-l0-2026-12-25/gpu-colab/colab-gpu -o ~/dev/scripts/colab-gpu && chmod 755 ~/dev/scripts/colab-gpu
```

```sh
PYTHON_KEYRING_BACKEND=keyrings.alt.file.PlaintextKeyring ~/.local/bin/colab usage
```

The last one prints a link. He opens it, signs in with the account of the Ultra plan and types the code into that terminal, never into
a chat. `~/dev/scripts/colab-gpu usage` then shows the balance without asking again. The token is a file that only his user can
read, `~/.local/share/python_keyring/keyring_pass.cfg`. It isn't encrypted, and it reaches his Google Cloud projects too, and the
Drive files that this client made. `colab logout` with the same variable deletes it, and
[his Google account](https://myaccount.google.com/connections) revokes it.

An agent then runs, with the host's address typed out:

```sh
./smoke-job.sh > job.tar.gz
tailscale ssh USER@HOST dev/scripts/colab-gpu run G4 5 < job.tar.gz
tailscale ssh USER@HOST dev/scripts/colab-gpu result ID > result.tar.gz
```

A job is a `.tar.gz` with a `run.sh` at its top. It runs on the VM, and what it leaves in `out/` comes back. The limits are at the top
of the script: 30 minutes a job, one job at a time, 40 units a day, none below a balance of 500, a VM over 20 units an hour is released
at once, and another card than the one asked for ends the job. **They bind the command, not the account:** whoever has a shell on the
minipc as David can read the token.

## For the benchmark of #6439, once its conditions hold

1. **Work without a card first.** Equal bytes on Mesa's software drivers and the count of bytes moved come before any unit is used.
2. **Ask David which card decides.** The issue names a rented RTX 5090, for its bus. The G4 may replace it only if he says so.
3. **Smoke test, then freeze.** Run `run.sh`, and record the card, driver, link, power limit, rate and the hashes that it prints. For
   the benchmark, compile with `GPU_ARCH=sm_120`, and keep the PTX's hash with the result.
4. **Prepare on this side.** Build PTX and the 100 MB of source before `colab new`, so the card only runs. Upload with
   `colab upload`, run with `colab exec`, fetch with `colab download` before `colab stop`: the VM's disk goes with it.
5. **Time from source in the host's memory to instruction rows in the host's memory,** both copies included. Time the driver's
   compile of the PTX, the start of CUDA and pinning apart, and report them. Interleave the arms and repeat in fresh processes.
6. **The opponent stays the 9700X:** step 8's eight cores, under its lock. The CPU of the Colab VM is another processor, shared
   with others, and decides nothing.
7. **Repeat on a second VM.** Colab gives no control over the host or its neighbours. If the two disagree by more than the
   margin of the gate, the result is open.
8. **Set a budget first:** `colab usage` before and after, and a limit of units agreed with David. 5 hours of G4 are about 60.

Slang, the issue's other language, isn't set up here.

## Files

- `kernel.c`: the kernel, and the CPU reference from the same source. `kernel.ptx`: `build.sh`'s output, for the notebook.
- `smoke.c`: the host program. It loads `libcuda.so.1` itself, so it needs no CUDA SDK.
- `a100-2026-12-27.txt`: the output of the run that passed.
- `colab-gpu`: the bounded command for agents. `smoke-job.sh`: the smoke test as a job for it.
- `smoke.py`: what runs on the VM. `run.sh`, `smoke.ipynb`: the two ways to start it.
