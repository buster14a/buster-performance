# Independent check on the earlier allocator

These 24 native profiles use the earlier PR 3631 compiler at 171b5cddb and the original spill-retention prototype. Its tagged code and machine-code objects were checked against the canonical implementation on all 34 translation units before measurement. The corresponding parent profiles were captured in the PR 3631 qualification. The current-main comparison for PR 3726 is documented in ../native.

At four text placements the candidate ran speedtest1 and five Lua scripts on CPU 2 under the shared Ryzen 7 9700X lock. Each SQLite hash and Lua output matched. The profiles archive includes the earlier parent tallies, new tagged counts, raw Callgrind data and outputs. traffic.tsv gives candidate minus parent counts.

Across all four layouts, the five Lua scripts together executed 2,363,903 fewer edge reloads, 2,670 fewer edge moves and 3,691 fewer ordinary spills. They also executed 339 more edge stores and 339 more ordinary reloads. SQLite executed 1,984,635–1,984,636 fewer edge reloads with a small increase in call saves and restores at every layout. These are the counts on the earlier PR 3631 allocator. The current-main comparison measured separately for PR 3726 showed unchanged Lua edge stores, ordinary spills, ordinary reloads and moves.
