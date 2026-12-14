# RAD Debugger correctness row with both tiers

The correctness row requests `--builds tier0,tier1,tape` on the real tree and `--builds tape` on the stand-in tree. Each passing row includes the expected tape rejection at `lnk.c`, five real units built in each mode, five tape object markers, and all eight runtime comparisons against clang `-O0`. [Buster issue #3880](https://github.com/buster14a/buster/issues/3880)

## Cloud runs

Each sample ran the full heading once on four CPUs of a shared AMD EPYC 9V74 cloud VM with a 16 GiB cgroup limit. The largest process RSS comes from Buster's parallel runner. The summed RSS is the largest sample across the runner and its descendants, polled every 100 ms. It can count shared pages more than once. The wall time includes package checks, the stand-in case, all program builds and all runtime comparisons.

| Compiler build | Wall time | Largest process RSS | Sampled summed RSS | Log |
|---|---:|---:|---:|---|
| Plain | 27.3 s | 2,596 MiB | 2,605.5 MiB | [none.log](none.log) |
| AddressSanitizer and UBSan | 49.9 s | 2,676 MiB | 3,225.6 MiB | [address.log](address.log) |
| ThreadSanitizer | 113.4 s | 8,831 MiB | 8,850.9 MiB | [thread.log](thread.log) |
| MemorySanitizer | 92.4 s | 5,342 MiB | 5,362.6 MiB | [memory.log](memory.log) |

## Reproduction

- Buster source starts at `7d7620708c8d1553f5a73e8bb85c86c091609029` with the #3880 correctness inventory change. The RAD tree is `5b0d5f67a46af5fffa52322e95a116dabf393103`, fetched by `tools/ci/fetch-raddebugger.sh`.
- The compiler and clang reference use the pinned clang 23.1.4 release (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`). Build with `BUSTER_HOST_ARCH=vector BUSTER_DEBUG_INFO=0 ./build.sh --config Release --jobs 4 --target compiler`. For sanitizer builds also set `BUSTER_SANITIZER` to `address`, `thread` or `memory`, set `BUSTER_LINKER=lld` and configure the report environment with `tools/ci/sanitizers.sh configure`.
- The cloud VM runs Debian 13. The logs record its X11, GL, EGL and FreeType module versions. GitHub-hosted CI installs the Ubuntu versions pinned by `tools/ci/raddebugger-packages.sh`.
- Set `BUSTER_CLANG_RESOURCE_DIR=$(clang -print-resource-dir)` and run this heading through the corresponding Buster executable. Audit the sanitizer reports with `tools/ci/sanitizers.sh audit` after the run.

```bash
awk '/^== / { in_rad = /^== Test the RAD Debugger/ } in_rad' tools/ci/correctness.tests \
  | taskset -c 0-3 build/compiler parallel --github --jobs 4 --timeout 600
```
