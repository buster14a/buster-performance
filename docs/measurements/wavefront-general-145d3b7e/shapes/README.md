# Expression samples

The diagnostic compiler wrote one 68-byte record at entry to four lowering routines.
The files are lossless hexadecimal rows compressed with XZ. Use
`xz -dc sqlite.hex.xz | xxd -r -p | sha256sum` to check a stream against
[the captured hashes](../raw/artifacts.final.txt). The process exited with a partially
flushed buffer. Discard the last short row and treat each file as a sample.

| File | Whole rows | Trailing bytes |
| --- | ---: | ---: |
| [SQLite](sqlite.hex.xz) | 67,222 | 40 |
| [Shell](shell.hex.xz) | 18,793 | 28 |
| [RAD](rad.hex.xz) | 215,702 | 40 |
| [Dense arithmetic](dense.hex.xz) | 210,341 | 44 |

Byte 0 identifies complex expressions (0), short expressions (1), calls (2) or
branch clauses (3). Byte 1 gives the number of token kinds, capped at 64. Two
reserved zero bytes precede the token kinds starting at byte 4. Unused bytes are zero.
Kinds follow [the earlier compiler](https://github.com/buster14a/buster/blob/f4fbca72ec81657793da8e592d0b7ad7c6b45787/src/buster/compiler/c_wavefront_base.h)
with register locals recorded as 8, stack locals as 9 and identifiers after
`->` or `.` as 10. Several routines can observe the same expression.
