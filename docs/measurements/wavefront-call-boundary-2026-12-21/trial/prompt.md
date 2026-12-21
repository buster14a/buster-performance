# The contestant's prompt

Sent verbatim with `create_session` at 08:31:39 UTC on 21 December 2026 as the new session's first message (title "Wavefront call-boundary conversions (#5557, #5669)", branch `claude/awesome-cerf-3gigyo-5669`). It names both issues and describes how the result would be accepted, but not the cases.

````text
David (the repository owner) asked the parent session (session_01TiDLntdrs2WcQWrvEJ71U3) to hand this task to one fresh session. You are that session; work on it alone, in this one session, following the repository's AGENTS.md (claim comments, David's sign-off for his directed sessions, attribution footer, one PR).

## Task

Fix the wavefront compiler's conversions at call boundaries in buster14a/buster, on `main`:

- https://github.com/buster14a/buster/issues/5557 (open): narrow arguments are passed unconverted.
- https://github.com/buster14a/buster/issues/5669 (open): the caller uses the whole register of a `_Bool`/`char`/`short` result.

Background, already merged: #5556 / PR #5617 (callee converts at `return`) and #5586 (arguments of calls through function pointers are converted to the parameter types). Read those and both open issues, including their comments, before you start. Treat every "Expected" section in the issues as a hypothesis, not as the specification: the specification is C17 plus the SysV x86-64 ABI as clang and gcc implement it.

What to do:

1. Work out who owns each conversion (caller or callee) for direct calls, prototyped calls through function pointers, and returned values, for every type narrower than `int` and `_Bool`. Write the answer down in the PR.
2. Design your own tests. Each side of a call must be buildable by a different compiler (wavefront, clang, gcc), at `-O0` and `-O2` for the reference compilers. Give a failing-before, passing-after demonstration on `main`.
3. Produce one pull request against `main` on your branch that fixes both issues and adds your tests to the repository's fixtures (read `docs/commands/wavefront.md` and `tests/wavefront/values/check.sh` first).
4. In the PR, list what you did not cover.

## How the result is accepted

After your PR is open and its CI is green, the parent session checks its head commit with tests you have not seen: the same C behaviour, with wavefront, clang -O2 and gcc -O2 on either side of each call, every pairing. A fix that passes when wavefront builds both sides and fails in a mixed pairing does not pass. So:

- Do not merge the PR and do not enable auto-merge. When CI is green on the head, stop pushing and reply to the parent session (send_message to session_01TiDLntdrs2WcQWrvEJ71U3) with the PR number, the head commit's full SHA, and your own list of uncovered cases. The parent replies with the result.
- Do not message the parent to ask what the unseen tests contain.

## Constraints

- Stay within the repository's rules: read AGENTS.md and the wavefront guide; `wf_gates`, the value fixtures, `style check`, `single_return check` and `check-call-graph` must stay green.
- This changes the code wavefront generates at every call with a narrow type. Follow the guide for what must be measured on the 9700X before merge and put main-versus-head numbers in the PR body; hold the host lock per run.
- No subagents: do the work in this one session.
````
