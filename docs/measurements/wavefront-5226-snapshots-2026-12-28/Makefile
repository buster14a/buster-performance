# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Offline reproduction with the pinned measurement checkout. Keep assertions enabled.
CC = gcc
.DEFAULT_GOAL := history
CFLAGS = -std=c17 -O2 -Wall -Wextra -Werror
D ?= ../wavefront-moonshot-b-census-2026-12-17/sub1a
OUT ?= build
DATA ?= observation/study/refs/sealed
# Check generated results without shipping execution logs or raw captures.
match = test "$$(sha256sum < "$(2)" | cut -d' ' -f1)" = "$$(awk -v name="$(1)" '$$2 == name {print $$1}' "$(CURDIR)/expected.sha256")"
Q ?= ../wavefront-6506-phase2-final-2026-12-27

.PHONY: witnesses
witnesses: history
	mkdir -p "$(OUT)"
	cd "$(D)" && sha256sum -c "$(CURDIR)/inputs.sha256"
	$(CC) $(CFLAGS) witness.c -o "$(OUT)/witness"
	$(CC) $(CFLAGS) certify.c -o "$(OUT)/certify"
	"$(OUT)/witness" "$(D)/unity_1a.tsv" "$(D)/edges_1a.tsv" "$(OUT)/bounds.tsv" "$(OUT)/proofs.tsv" > "$(OUT)/witness.tsv"
	$(call match,witness.tsv,$(OUT)/witness.tsv)
	$(call match,proofs.tsv,$(OUT)/proofs.tsv)
	"$(OUT)/certify" "$(D)/unity_1a.tsv" "$(D)/edges_1a.tsv" "$(OUT)/proofs.tsv"

.PHONY: placements
placements:
	mkdir -p "$(OUT)"
	cd "$(Q)" && echo '7b2b249f10221fa85e3d95f902ebec200afd1419481274d3397cbf9419b5c8f2  sha256sums.txt' | sha256sum -c - && sha256sum --quiet -c sha256sums.txt
	$(CC) $(CFLAGS) placement.c -o "$(OUT)/placement"
	"$(OUT)/placement" "$(Q)" "$(OUT)/placement-summary.tsv" "$(OUT)/published.txt" > "$(OUT)/placement.tsv"
	$(call match,placement.tsv,$(OUT)/placement.tsv)
	$(call match,placement-summary.tsv,$(OUT)/placement-summary.tsv)
	cat "$(Q)/cc/table.md" "$(Q)/opt/table.md" | grep -E '^\| (sqlite3|shell|lua33|musl1336|ctest220|raddbg|radbin|lnk) \|' | cmp - "$(OUT)/published.txt"
	awk 'NR>1 {s+=$$4; k+=$$5; n+=$$3} END {print n, "cells,",s,"samples,", k, "early stops";exit (n!=128 || s!=35904 || k!=125)}' "$(OUT)/placement-summary.tsv"

.PHONY: check history
history:
	mkdir -p "$(OUT)"
	cd "$(D)" && sha256sum -c "$(CURDIR)/inputs.sha256"
	$(CC) $(CFLAGS) fragment.c -o "$(OUT)/fragment"
	"$(OUT)/fragment" > "$(OUT)/fragment.s"
	as --64 -o "$(OUT)/serial.o" serial.s
	as --64 -o "$(OUT)/fragment.o" "$(OUT)/fragment.s"
	cmp "$(OUT)/serial.o" "$(OUT)/fragment.o"
	sha256sum "$(OUT)/serial.o" "$(OUT)/fragment.o"
	$(CC) $(CFLAGS) replay.c -o "$(OUT)/replay"
	"$(OUT)/replay" "$(D)/unity_1a.tsv" "$(D)/edges_1a.tsv" "$(OUT)/coordinator.tsv" "$(OUT)/runs.tsv" > "$(OUT)/schedules.tsv" 2> "$(OUT)/trace.txt"
	$(call match,trace.txt,$(OUT)/trace.txt)
	$(call match,schedules.tsv,$(OUT)/schedules.tsv)
	$(call match,coordinator.tsv,$(OUT)/coordinator.tsv)
	$(call match,runs.tsv,$(OUT)/runs.tsv)
	$(CC) $(CFLAGS) bounds.c -o "$(OUT)/bounds"
	"$(OUT)/bounds" --small > "$(OUT)/small.txt"
	$(call match,small.txt,$(OUT)/small.txt)
	"$(OUT)/bounds" "$(D)/unity_1a.tsv" "$(D)/edges_1a.tsv" "$(OUT)/thresholds.tsv" > "$(OUT)/bounds.tsv" 2> "$(OUT)/trace-bounds.txt"
	$(call match,trace.txt,$(OUT)/trace-bounds.txt)
	$(call match,bounds.tsv,$(OUT)/bounds.tsv)
	$(call match,thresholds.tsv,$(OUT)/thresholds.tsv)

check: history
	$(CC) $(CFLAGS) online.c -o "$(OUT)/online"
	"$(OUT)/online" "$(D)/unity_1a.tsv" "$(D)/edges_1a.tsv" "$(DATA)" "$(OUT)/online.tsv" "$(OUT)/capacity.tsv" "$(OUT)/growth.tsv" "$(OUT)/revisions.tsv" 2> "$(OUT)/trace-online.txt"
	$(call match,trace.txt,$(OUT)/trace-online.txt)
	$(call match,online.tsv,$(OUT)/online.tsv)
	$(call match,capacity.tsv,$(OUT)/capacity.tsv)
	$(call match,growth.tsv,$(OUT)/growth.tsv)
	$(call match,revisions.tsv,$(OUT)/revisions.tsv)
	awk -F '\t' 'FNR==NR && FNR>1 {s[$$1,$$2,$$3,$$4,$$5]=$$7;next}{k=$$1 SUBSEP $$2 SUBSEP $$4 SUBSEP $$5 SUBSEP $$6; if(k in s){n++;bad+=($$8<s[k])}} END {print n, "bound comparisons,",bad,"violations"; exit (n!=132 || bad)}' "$(OUT)/bounds.tsv" "$(OUT)/online.tsv"
	awk -F '\t' 'FNR==NR && $$2=="cursor" {x[$$1,$$3,$$4]=$$6;next} $$2=="hint" && $$3=="cursor" && $$6==0 && $$4!=7 && $$5!=1 {n++; bad+=($$8!=x[$$1,$$5,$$4])} END {print n, "tick comparisons,",bad,"mismatches"; exit (n!=60 || bad)}' "$(OUT)/schedules.tsv" "$(OUT)/online.tsv"
	awk -F '\t' 'FNR==NR && $$2=="cursor" {x[$$1,$$3,$$4,$$5]=$$6;next} $$2=="hint" && $$3=="cursor" && $$4==7 && $$5==256 {n++; bad+=($$9!=x[$$1,$$5,$$4,$$6])} END {print n, "coordinator comparisons,",bad,"mismatches"; exit (n!=18 || bad)}' "$(OUT)/coordinator.tsv" "$(OUT)/online.tsv"
