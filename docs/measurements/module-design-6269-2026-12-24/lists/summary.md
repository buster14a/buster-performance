| Module | Functions | Inline | Types | Fields | Enumerators | Macros | Tables | Used by |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| `base` | 0 | 0 | 0 | 0 | 0 | 5 | 0 | cpu 2 os 1 arena 2 lane 2 exit_helper 3 link 2 import 3 runtime 1 script 1 write 3 order 1 resolve 4 unwind 3 debug 3 convert 3 gc 1 relink 2 driver 2 number 1 engine 3 type 4 numeral 2 scan 2 intern 3 object 3 encode 2 pp 4 lex 3 lower 3 unit 2 preamble 3 trace 1 ir 2 capture 3 b1 3 b2 2 enc 1 enc_wide 2 emit 2 codegen 1 opt 1 cxx_text 1 cxx_names 1 cxx_tape 1 cxx_index 1 entry 3 |
| `string` | 5 | 0 | 3 | 6 | 0 | 3 | 0 | sha256 3 file 5 json 13 link 3 import 3 runtime 3 script 3 write 3 options 3 resolve 3 unwind 3 converted 1 debug 3 convert 3 literals 1 gc 3 place 3 relink 3 driver 3 daemon 3 |
| `sha256` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | |
| `file` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | |
| `json` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | |
| `isa` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | |
| `cpu` | 3 | 0 | 1 | 0 | 2 | 1 | 0 | entry 7 |
| `os` | 0 | 10 | 0 | 0 | 0 | 30 | 0 | engine 3 type 1 numeral 2 intern 3 object 11 pp 19 lex 3 lower 8 unit 18 preamble 6 trace 8 ir 4 verify 1 interp 4 recognize 1 b2_verify 1 b2_interp 3 capture 3 b1 3 b2 1 codegen 2 opt 3 cxx_text 5 cxx_tape 2 cxx_print 3 cli 15 opt_cli 13 entry 12 |
| `arena` | 12 | 0 | 2 | 5 | 0 | 3 | 2 | lane 7 exit_helper 4 link 6 import 5 runtime 7 script 2 write 7 options 3 resolve 6 unwind 4 debug 6 convert 8 literals 5 gc 6 place 4 relink 2 driver 10 daemon 7 entry 2 |
| `lane` | 26 | 0 | 5 | 5 | 0 | 7 | 1 | exit_helper 4 link 14 import 4 write 18 resolve 18 unwind 4 debug 13 convert 20 literals 13 gc 4 place 4 driver 27 daemon 23 |
| `exit_helper` | 1 | 0 | 0 | 0 | 0 | 0 | 0 | entry 1 |
| `inflate` | 1 | 0 | 0 | 0 | 1 | 0 | 0 | import 2 debug 2 relink 2 |
| `zstd` | 1 | 0 | 0 | 0 | 1 | 0 | 0 | debug 2 relink 2 |
| `link` | 45 | 4 | 10 | 66 | 1 | 86 | 1 | import 149 runtime 2 write 148 options 1 resolve 10 unwind 1 converted 3 debug 2 convert 145 literals 48 gc 92 place 31 relink 39 driver 51 daemon 44 |
| `import` | 56 | 10 | 24 | 154 | 20 | 9 | 1 | runtime 43 write 1 resolve 164 unwind 6 converted 1 debug 20 convert 135 gc 13 place 5 relink 15 driver 22 daemon 30 |
| `runtime` | 11 | 0 | 4 | 17 | 8 | 0 | 1 | resolve 24 convert 13 driver 16 daemon 1 |
| `script` | 10 | 0 | 3 | 71 | 0 | 25 | 0 | write 86 convert 9 place 53 relink 18 driver 41 |
| `response` | 2 | 0 | 0 | 0 | 0 | 0 | 1 | daemon 3 entry 3 |
| `write` | 15 | 9 | 24 | 201 | 35 | 29 | 0 | options 1 unwind 5 converted 3 debug 59 convert 38 literals 22 gc 19 place 23 relink 9 driver 75 daemon 142 |
| `options` | 5 | 0 | 1 | 45 | 0 | 0 | 0 | driver 50 daemon 1 |
| `order` | 5 | 0 | 0 | 0 | 0 | 0 | 0 | resolve 3 convert 2 |
| `resolve` | 20 | 0 | 11 | 154 | 24 | 14 | 0 | debug 14 convert 112 literals 3 gc 23 place 16 relink 13 driver 123 daemon 58 entry 1 |
| `unwind` | 5 | 0 | 4 | 23 | 5 | 0 | 0 | converted 1 convert 24 gc 31 daemon 3 |
| `converted` | 0 | 0 | 7 | 81 | 29 | 0 | 0 | debug 13 convert 114 literals 7 gc 28 place 3 relink 18 driver 43 daemon 5 |
| `debug` | 14 | 2 | 3 | 27 | 0 | 3 | 0 | convert 13 literals 34 daemon 9 |
| `convert` | 7 | 0 | 2 | 31 | 0 | 0 | 0 | gc 6 place 1 driver 33 daemon 2 |
| `literals` | 5 | 2 | 1 | 9 | 0 | 1 | 0 | driver 5 daemon 15 |
| `gc` | 1 | 0 | 1 | 1 | 0 | 0 | 0 | driver 3 |
| `place` | 3 | 0 | 1 | 7 | 0 | 1 | 0 | driver 12 |
| `relink` | 1 | 0 | 1 | 3 | 0 | 0 | 0 | driver 5 |
| `driver` | 10 | 0 | 2 | 41 | 0 | 1 | 0 | daemon 53 entry 1 |
| `wire` | 0 | 0 | 3 | 10 | 7 | 2 | 0 | daemon 22 entry 22 |
| `daemon` | 3 | 0 | 0 | 0 | 0 | 1 | 0 | **resolve 1** entry 3 |
| `opt_isa` | 0 | 0 | 0 | 0 | 0 | 66 | 0 | **lower 2** ir 12 mop 9 b2_verify 5 capture 66 b1 2 enc 9 enc_wide 15 emit 1 codegen 2 opt_cli 34 |
| `opt_state` | 0 | 0 | 14 | 92 | 45 | 85 | 0 | **engine 1** **pp 2** **lower 12** **unit 6** **preamble 5** capture 211 b1 83 codegen 15 opt 38 opt_cli 47 entry 15 |
| `cxx_token` | 0 | 0 | 0 | 0 | 200 | 0 | 0 | cxx_words 122 **engine 1** **scan 1** **pp 2** cxx_text 39 cxx_tape 42 cxx_index 87 cxx_print 67 entry 1 |
| `cxx_words` | 0 | 0 | 0 | 3 | 0 | 1 | 1 | cxx_state 1 **intern 1** cxx_text 5 |
| `cxx_state` | 0 | 0 | 8 | 17 | 15 | 20 | 0 | **engine 1** **intern 1** **pp 5** **lex 2** cxx_text 5 cxx_names 10 cxx_tape 2 cxx_index 46 cxx_print 23 cli 3 |
| `number` | 13 | 13 | 6 | 4 | 13 | 1 | 0 | type 5 numeral 13 pp 3 constant 25 lower 15 interp 28 b2_interp 14 b1 3 |
| `engine` | 3 | 15 | 50 | 627 | 281 | 173 | 0 | integer 16 type 43 predefs 3 numeral 5 scan 67 intern 203 object 29 encode 29 pp 294 lex 99 constant 22 lower 464 unit 300 preamble 260 trace 206 ir 1 capture 85 b1 176 codegen 18 opt 12 cxx_text 25 cxx_names 5 cxx_tape 33 cxx_index 8 cxx_print 4 cli 32 opt_cli 3 entry 21 |
| `integer` | 1 | 1 | 1 | 0 | 3 | 0 | 0 | pp 3 constant 6 lower 1 |
| `type` | 15 | 73 | 5 | 66 | 1 | 55 | 0 | numeral 3 scan 1 intern 4 object 1 pp 6 constant 39 lower 203 unit 49 preamble 30 trace 24 capture 52 b1 97 cxx_print 2 |
| `predefs` | 0 | 0 | 0 | 0 | 0 | 24 | 25 | intern 1 pp 24 unit 33 |
| `numeral` | 5 | 9 | 1 | 12 | 4 | 3 | 1 | scan 10 intern 22 pp 28 lex 4 constant 11 lower 19 unit 14 preamble 12 trace 4 capture 2 b1 11 cxx_text 2 cxx_print 8 |
| `scan` | 15 | 31 | 3 | 7 | 0 | 11 | 6 | intern 8 pp 56 lex 48 lower 5 unit 1 preamble 3 capture 1 b1 2 cxx_text 4 cxx_tape 2 cxx_index 1 cxx_print 1 |
| `intern` | 17 | 44 | 4 | 65 | 9 | 17 | 2 | object 13 pp 81 lower 55 unit 84 preamble 37 trace 8 capture 19 b1 25 codegen 6 opt 5 cxx_text 7 cxx_tape 2 cxx_index 1 cxx_print 2 |
| `object` | 14 | 14 | 1 | 108 | 0 | 16 | 0 | encode 37 lex 2 lower 116 unit 81 preamble 43 capture 2 b1 40 codegen 43 opt 13 cli 2 entry 4 |
| `encode` | 7 | 7 | 1 | 15 | 89 | 10 | 0 | **object 1** lower 125 unit 13 preamble 6 trace 12 capture 5 codegen 7 |
| `pp` | 55 | 12 | 10 | 172 | 0 | 5 | 0 | **intern 1** lex 32 lower 7 unit 173 preamble 108 capture 4 codegen 1 cxx_text 56 cxx_tape 7 cxx_index 1 cxx_print 3 cli 11 |
| `lex` | 1 | 1 | 1 | 11 | 0 | 0 | 0 | lower 5 unit 12 preamble 4 entry 1 |
| `constant` | 19 | 5 | 2 | 17 | 34 | 2 | 0 | lower 79 b1 1 |
| `lower` | 98 | 70 | 12 | 150 | 67 | 29 | 1 | **type 1** unit 104 preamble 74 trace 13 capture 58 b1 306 enc 1 codegen 8 opt 6 cxx_tape 1 entry 1 |
| `unit` | 10 | 2 | 0 | 0 | 63 | 12 | 0 | preamble 75 cli 2 entry 17 |
| `preamble` | 4 | 2 | 1 | 1 | 0 | 1 | 0 | cli 2 entry 9 |
| `trace` | 11 | 0 | 0 | 0 | 0 | 0 | 0 | **engine 4** **encode 1** **lower 7** **unit 1** |
| `ir` | 52 | 46 | 20 | 210 | 491 | 49 | 9 | mop 157 verify 352 interp 432 recognize 161 b2_verify 214 b2_interp 177 b1 474 b2 263 enc 1 emit 175 codegen 47 |
| `mop` | 0 | 17 | 9 | 100 | 398 | 65 | 4 | verify 3 b2_verify 259 b2_interp 198 b2 283 enc 361 emit 216 codegen 9 |
| `verify` | 2 | 0 | 0 | 0 | 0 | 0 | 0 | interp 1 codegen 1 |
| `interp` | 27 | 1 | 4 | 22 | 1 | 8 | 0 | b2_interp 63 |
| `recognize` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | |
| `b2_verify` | 3 | 0 | 0 | 0 | 0 | 0 | 0 | codegen 3 |
| `b2_interp` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | |
| `capture` | 22 | 10 | 0 | 68 | 0 | 0 | 0 | **intern 3** **pp 2** **lower 40** **unit 3** b1 53 codegen 15 opt 40 opt_cli 4 entry 3 |
| `b1` | 34 | 2 | 5 | 42 | 5 | 3 | 0 | **lower 57** codegen 34 |
| `b2` | 1 | 6 | 2 | 4 | 1 | 3 | 1 | emit 6 codegen 13 |
| `enc` | 2 | 0 | 4 | 19 | 19 | 1 | 0 | emit 19 codegen 26 |
| `enc_wide` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | |
| `emit` | 2 | 0 | 1 | 7 | 1 | 3 | 0 | codegen 14 |
| `codegen` | 8 | 0 | 0 | 1 | 0 | 1 | 1 | **lower 2** **capture 1** opt 7 opt_cli 1 |
| `opt` | 4 | 0 | 0 | 0 | 0 | 0 | 0 | **unit 2** entry 2 |
| `cxx_text` | 16 | 5 | 0 | 10 | 0 | 0 | 1 | **scan 2** **intern 6** **pp 21** **lex 5** **unit 4** cxx_tape 1 cxx_index 1 cxx_print 2 cli 3 entry 1 |
| `cxx_names` | 2 | 0 | 0 | 6 | 0 | 0 | 0 | cxx_tape 4 cxx_index 8 cxx_print 2 |
| `cxx_tape` | 2 | 0 | 0 | 4 | 0 | 0 | 0 | **unit 2** cxx_index 4 cxx_print 4 entry 2 |
| `cxx_index` | 1 | 0 | 0 | 3 | 0 | 0 | 0 | cxx_print 3 entry 2 |
| `cxx_print` | 2 | 0 | 0 | 0 | 0 | 0 | 0 | entry 2 |
| `cli` | 13 | 0 | 2 | 11 | 0 | 1 | 1 | opt_cli 11 entry 23 |
| `opt_cli` | 5 | 0 | 0 | 0 | 0 | 0 | 0 | entry 5 |
| `entry` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | |
