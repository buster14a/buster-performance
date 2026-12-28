# GCC's C torture `execute` programs before and after library builtins (buster#6555)

1,695 programs as written: `gcc.c-torture/execute` and its `ieee` directory from GCC 13.3.0, in Ubuntu's `gcc-13-source` 13.3.0-6ubuntu2~24.04.2 (`gcc-13.3.0.tar.xz`, SHA-256 `0845e9621c9543a13f484e94584a49ffc0129970e9914624235fc1d061a0c083`). Each is compiled with `-std=gnu17`, linked by gcc with `-lm` and run, in a cloud container. main is `1c4e6c05d`, head `4166364d9` (buster#6652). No test directives or patches, so clang 23.1.4 refuses 699 of them as well, mostly old C.

| Driver | main passes | head passes | newly passing | lost |
| --- | ---: | ---: | ---: | ---: |
| `buster-cc` | 573 | 932 | 359 | 0 |
| `buster-opt -O2` | 584 | 930 | 346 | 0 |

Five programs compile now and don't pass. `20230630-2` and `20230630-4` abort with clang's build, too. `scal-to-vec1` to `3` abort on main as well once `__builtin_abort` is `abort`: `vector_size` in front of a local declaration's type is dropped (buster#5573).

`results.txt` has a line a program: name, main and head with `buster-cc`, main and head with `buster-opt -O2`, clang `-O0`. `one.sh` makes a line, `counts.py` the counts in `counts.txt`.
