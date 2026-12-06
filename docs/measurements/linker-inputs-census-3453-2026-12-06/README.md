# The linker's inputs: how often the readers' scalar routes are reached (#3453)

2026-12-06. [buster14a/buster#3453](https://github.com/buster14a/buster/issues/3453), Phase D of
[#2924](https://github.com/buster14a/buster/issues/2924), lists the scalar routes the linker's readers fall into when
their vector paths give up. The issue's list was made by reading the code; this counts the routes in real links, as it
asks before anything is vectorized.

`census.patch` (against `e2537dc2b`, main `8abd0cf94` with
[buster14a/buster#4348](https://github.com/buster14a/buster/pull/4348); not for merge) counts, into a file
`BUSTER_IMPORT_CENSUS` names, each reader's inputs by the route that read them: `import_object`, `import_archive`,
`import_archive_lazy` and `import_library` (`import.c`), the foreign linker's headers and symbols (`foreign.c`), its
debug relocations' batches (`foreign_debug.c`) and bind's pieces (`bind.c`). `read.py` prints the counters; `run.sh` and
`run-g.sh` are the links: `hello.c`, the `sqlite3` shell and Lua 5.4.8 by the driver against the container's glibc 2.39,
without and with `-g`. Develop build, in the session's container: the counts don't depend on the machine.

## Without `-g` (`c2/`)

| Link | Archive indexes: vector, scalar | Libraries: vector, scalar | Objects' headers: vector, exact | Symbols: by vector, one at a time |
| --- | ---: | ---: | ---: | ---: |
| `hello`, dynamic | 2, 0 | 3, 0 | 6, 0 | 21, 0 |
| `hello`, static | 3, 0 | 0, 0 | 430, 0 | 3,627, 0 |
| `hello`, static PIE | 3, 0 | 0, 0 | 431, 0 | 3,645, 0 |
| `sqlite3`, dynamic | 2, 0 | 5, 0 | 8, 0 | 607, 0 |
| `sqlite3`, static | 5, 0 | 0, 0 | 700, 0 | 6,655, 0 |
| Lua, dynamic | 2, 1 | 5, 0 | 38, 0 | 1,310, 0 |
| Lua, shared library | 2, 0 | 3, 0 | 37, 0 | 1,303, 0 |
| Lua, static | 5, 0 | 0, 0 | 650, 0 | 6,181, 0 |

- `foreign_headers_exact` and `foreign_symbol_exact`: no object and no symbol of any link.
- `import_library_scalar`: no library (libc.so.6, ld.so, libm, libgcc_s, libdl's).
- `import_archive_lazy_scalar`: one archive, Lua's `-ldl`: glibc 2.39's `libdl.a` is the 8 bytes of an archive's magic,
  with no index for the vector path to read.
- `import_object` (both routes), `import_archive` (whole archives) and bind's joins: not called. The driver's links go
  through the foreign linker, which reads objects itself; these serve `test-`/`benchmark-` commands' direct links.

## With `-g` (`c3/`)

The static links' debug relocations, eight a batch (`foreign_debug_check_vector`):

| Link | Batches by vector | their relocations | Batches one at a time | their relocations |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3`, static | 3,403 | 27,205 | 1 | 8 |
| Lua, static | 1,010 | 7,828 | 21 | 138 |

The other routes count as without `-g`. (`hello` with `-g`, and the dynamic links with `-g`, don't go through the
foreign linker.)

## What this says

Of #3453's open routes, the debug relocations' rare batches are the only one a C program's link reaches for more than
an empty archive, and they are 0.03 to 1.7% of a link's debug relocations. The rest are reached by inputs these links
don't have (`-fcommon` objects, archives without an index, objects with COMDAT groups to discard) or by malformed ones.
Under #2924's rule they still go, by the vector path covering them with a fixture; the census says none of them is
where a link's time is.
