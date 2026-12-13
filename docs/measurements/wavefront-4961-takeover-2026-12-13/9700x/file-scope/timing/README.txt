Timing copies of f8bbbd890 (patches/t-fsg*.patch; rdtsc counters printed by a destructor, built with -D_exit=exit), run on
sqlite3.c on the 9700X under the host lock. "--perf-stages 5" runs count all of that run's iterations (about 20 compiles);
the per-compile figures divide by that. Each rdtsc read costs about 17 TSC, so parts shorter than about 50 TSC are
inflated by the timers themselves. Lines copied from the runs' output.

t-fsg (--perf-stages 5): FILE_SCOPE time between function bodies, by what the stretch held
FSGAP header-only: 51954 stretches 15144446 tsc (43.6%), with other items: 2667 stretches 14573456 tsc (42.0%), tile tails: 315 4988716 tsc (14.4%)

t-fsg2 (--perf-stages 5): a header-only stretch in parts
FSGAP header-only: 51954 stretches 15023428 tsc (43.7%), with other items: 2667 stretches 14157696 tsc (41.2%), tile tails: 315 5169634 tsc (15.0%)
FSPART header-only stretches: return+loop 10.1%, specifiers+name 15.5%, paren check+params 49.1%, after params 25.2% (tsc per stretch 289)

t-fsg3 (one cold compile): parameters by parser path
FSGAP header-only: 2474 stretches 768738 tsc (30.3%), with other items: 127 stretches 1505647 tsc (59.4%), tile tails: 15 260262 tsc (10.3%)
FSPARAM int-fast 1290 typedef-fast 3875 general 2424 void 55 variadic 26 other 0; general tsc 213660 (88 each)
FSPARAM general first kind 1 (IDENT): 803; 65 (void): 264; 66 (char): 89; 68 (int): 399; 78 (const): 774
FSPARAM general second kind 1 (IDENT): 265; 58 (*): 1184; 66 (char): 481; 65 (void): 76; 16: 108; 17: 119; 23: 136

t-fsg4 (--perf-stages 5): after-parameter part of a header-only stretch
FSGAP header-only: 51954 stretches 18603075 tsc (48.6%), with other items: 2667 stretches 14356513 tsc (37.5%), tile tails: 315 5283520 tsc (13.8%)
FSPART header-only stretches: return+loop 8.0%, specifiers+name 12.8%, paren check+params 44.2%, after params 34.9% (tsc per stretch 358)
FSAFTER trailing attrs+K&R 21.2%, binds 32.8%, body_end scan 24.3%, defer check 21.7% (tsc per stretch 125)
FSPARAM int-fast 27090 typedef-fast 81375 general 50904 void 1155 variadic 546 other 0; general tsc 3907079 (77 each)

t-fsg5 (--perf-stages 5): non-definition items by first token (and whether they took the lazy-prototype path)
FSITEM first kind  68 (int)     lazy proto: 3864 items, 1.9% of non-definition item time, 83 tsc each
FSITEM first kind  72 (struct)  other     : 5124 items, 11.3% of non-definition item time, 367 tsc each
FSITEM first kind  74 (enum)    other     : 420 items, 1.3% of non-definition item time, 531 tsc each
FSITEM first kind  75 (typedef) other     : 10668 items, 8.0% of non-definition item time, 125 tsc each
FSITEM first kind  76 (static)  other     : 2310 items, 28.6% of non-definition item time, 2060 tsc each
FSITEM first kind  76 (static)  lazy proto: 22617 items, 10.1% of non-definition item time, 74 tsc each
FSITEM first kind  77 (extern)  lazy proto: 47775 items, 35.5% of non-definition item time, 124 tsc each

t-fsg6 (--perf-stages 5): extern lazy prototypes in parts (four timer reads each, so the parts are mostly timer cost)
FSPROTO extern lazy protos 47775 (46389 with trailing attributes, 34839 through the general specifier path, 5.1 param tokens each): specifiers+name 24.0%, paren scan+peek+check 24.5%, trailing attributes 26.9%, binds+store 24.6% (133 tsc each)

Trace census (BUSTER_WF_ENABLE_TRACE=1, --census, one compile):
file_scope: fn_decl=3670 fn_def=2608 fn_used=2602 var_decl=19 var_def=102 var_used=234 struct_decl=0 struct_def=366 typedef_decl=508
expanded_toks=702361 file_scope_toks=152714 (21.7%) func_body_toks=549647 (78.3%) funcs=2602
