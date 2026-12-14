# Same-block store-to-load forwarding

This narrower policy checks scalar loads for a store of the same type and exact SSA pointer within eight rows of the same block. Only constants, copies, casts and simple address arithmetic may intervene. Observable accesses, volatile-slot functions and undef operands are excluded. The existing full optimizer remains the reference. This candidate is measured only at the Tier 1 opt-in hook.

Four of the 34 controlled program objects changed. The SQLite verification hash and five Lua outputs still matched. On the 9700X the candidate added 0.23% to SQLite compile cycles and 0.69% to Lua compile cycles. Generated-program instructions fell slightly, by 0.01% and 0.02%, while runtime cycles rose 0.76% and 2.14%. This more selective rule also misses #2826’s performance criteria. Keep it out of the compiler.
