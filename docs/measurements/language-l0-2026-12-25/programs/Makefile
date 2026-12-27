# Build in an empty directory outside this record with make -f /path/to/programs/Makefile.
HERE := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
VPATH := $(HERE)
CC = clang
CFLAGS = -std=gnu17 -O2 -Wall -Wextra -Werror -ffp-contract=off
reference: reference.c
	$(CC) $(CFLAGS) $< -o $@
check-reference: reference
	./reference $(HERE)sanity.bbb 1 > sanity.got
	diff -u $(HERE)sanity.out sanity.got
.PHONY: check-reference
