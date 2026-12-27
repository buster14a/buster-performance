# Build in an empty directory outside this record with make -f /path/to/programs/Makefile.
HERE := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
VPATH := $(HERE)
CC = clang
CFLAGS = -std=gnu17 -O2 -Wall -Wextra -Werror -ffp-contract=off
reference: reference.c inputs.h native.h
	$(CC) $(CFLAGS) $< -o $@
check-reference: reference
	./reference $(HERE)sanity.bbb 1 > sanity.got
	diff -u $(HERE)sanity.out sanity.got
.PHONY: check-reference
CLANGINC ?= /usr/lib/llvm-22/include
CLANGLIB ?= -L/usr/lib/llvm-22/lib -lclang
from: from.c
	$(CC) $(CFLAGS) -I$(CLANGINC) $< $(CLANGLIB) -o $@
pack: pack.c
	$(CC) $(CFLAGS) $< -o $@
original: original.c
	$(CC) $(CFLAGS) -I$(CLANGINC) $< $(CLANGLIB) -o $@
limits: limits.c
	$(CC) $(CFLAGS) $< -o $@
to: to.c
	$(CC) $(CFLAGS) $< -o $@
count: count.c
	$(CC) $(CFLAGS) $< -o $@
object: object.c
	$(CC) $(CFLAGS) $< -o $@
