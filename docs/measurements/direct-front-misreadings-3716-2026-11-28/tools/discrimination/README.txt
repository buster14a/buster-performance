main.c with a copy of the change's c_direct.c, edited so that its #3716 test reports each section and resets
(section 0 lines, 1 skipped literals, 2 prefixes, 3 line comments, 4 the 64 KB name, only with LONG=1, 5 C23 u8), and
runs alone with ONLY=1. disc-base links it with main's c_direct_lex.c and c_direct_cc.c, disc-head with the change's:
  clang -march=native -O1 -g -fwrapv -funsigned-char -fno-strict-aliasing -w -DBUSTER_EXECUTABLE_UNIT \
        -DBUSTER_HOST_SSP_DEFAULT=BUSTER_PREDEFINES_SSP_OFF -Isrc main.c src/buster/compiler/c_direct.c -o disc-base -lm -lpthread
