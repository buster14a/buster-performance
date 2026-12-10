# convertvector faults, second run (40 faults against 7b2205cc1, 2026-12-09)

32 caught. Survivors:
- 0, 1 (a scalar on either side passes the vector test): every scalar fixture also failed the lane count. Killed by
  28aa96fee's pointer cases (an int* is two int "lanes", as a D2): rerun in faults 3.
- 12 (a shuffle of 16 bytes taken as a prefix): killed by "the same of an operation on a shuffle of 16 bytes"
  (target features, NULL): rerun in faults 3.
- 11, 28 (converted_bytes ignored, the path's and the driver's): value-equivalent. A prefix is under 16 bytes and the
  result at least 16, so the row widens; its forms follow out.bytes, and only the 8/16-bit-integer-to-float step's int
  width (4 * out.lanes) grows (zmm in place of xmm), the low lanes the same. Narrowing a prefix can't arise (its result
  would be under 16 bytes, no vector of the path).
- 20 (the prefix copy only 16 bytes of a wider operand): value-equivalent; the conversion reads only the prefix's first
  bytes (< 16), which the copy holds.
- 24 (the copy test without kind == LOCAL, reg == RBP): equivalent; only a frame value has a negative rbp
  displacement, and temporaries' slots are unique within an expression (tape_cc_temp_slot), so a value of the copy's
  slot and type is the copy.
- 35 (no lead entry for TAPE_KW_CONVERTVECTOR): equivalent; lead SINGLE + 4 has no case of its own, and the dispatch's
  default (any unlisted lead) is tape_cc_operand_slow as well. The entry mirrors va_arg's.
