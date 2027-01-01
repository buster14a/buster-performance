<pack>
This pack is the evidence for one question: how to make Wavefront, the C17 compiler of buster14a/buster, faster on one
thread of a Zen 5 desktop CPU (Ryzen 7 9700X). It holds measurement records, notes and the hot source. Everything in it
was measured on that machine unless it says "modelled", "estimated" or "bound".

How to read it:
- The newest record (30 December) is the state to beat. Older records describe older code: their counts moved since, their
  reasons mostly did not.
- "0C" means a cold process, one thread, full C17, a standalone object, nothing kept between runs.
- Two prices occur. 0.19 cycles an instruction with 26 to 35 a misprediction holds for sums over a whole compile; 0.235 and
  29.4 were fitted later on single changes. A misprediction behind a longer dependent chain costs more.
- Absent on purpose: the record of 26 December "arch-10x-search". Its prototype front end is slower than the real one
  (about 7.3 ms against 3.7 for the same stages), so its speedups don't carry over.
