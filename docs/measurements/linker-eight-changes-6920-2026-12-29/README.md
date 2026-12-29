# Eight linker changes together (#6920): link time

29 December 2026 · Ryzen 7 9700X · [PR #6920](https://github.com/buster14a/buster/pull/6920) · `b5c7b39e8` over `345f11aa3` · `wf_bench --linker`

**Over the 1% limit in the smallest link. The owner decided to merge it as it is.**

| Row | main, ms | head, ms | head / main | Verdict |
| --- | ---: | ---: | ---: | --- |
| hello, PIE, default lanes | 0.621 | 0.629 | 1.014 | over 1% |
| hello, PIE, one lane | 0.385 | 0.391 | 1.015 | over 1% |
| hello, static, default lanes | 1.973 | 1.986 | 1.007 | undecided after 20 holds |
| hello, static, one lane | 1.326 | 1.339 | 1.010 | undecided after 20 holds |

The other 16 whole links and all 15 relinks through the daemon are within their limits. `report.txt` has every row.

**The cause, as far as it is known:** a fixed cost for each link. On another machine (a Ryzen 9 7940HS, counts only), "hello" as a PIE takes 297 page faults instead of 288, 1.4% more user instructions and 1.3% more kernel instructions. 7 of the new faults are in `memset`, so about 7 more pages of the linker's own tables are cleared. Which table it is, and that these faults are the whole difference, isn't shown.
