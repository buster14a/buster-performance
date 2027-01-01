# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Reproducible symbol-order-only relink for t7s from t6s/order and the exact
# unstripped t4s/t5s objects (t4s/pPAD/pad.o, t5s/pPAD/cc.o, t5s/pPAD/optimizer.o).
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000

t7_dir := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
bp_root := $(abspath $(t7_dir)../bp/docs/measurements)
source_dir := $(bp_root)/startup-00129-7187-2027-01-01
qual_dir := $(bp_root)/relink-qualification-7187-2027-01-01
include $(source_dir)/build/layout.mk

t7_flag := -Wl,--symbol-ordering-file=t7s/order
t7_images := $(foreach p,$(pads),t7s/p$(p)/buster-cc)
manifests_all := -c $(qual_dir)/build/frozen.sha256 -c $(qual_dir)/build/trial.sha256 -c $(qual_dir)/build/layout.sha256 -c $(qual_dir)/build/private.sha256

.NOTPARALLEL:
.PHONY: t7-order t7-link t7-audit

t7-order:
	@test -f t6s/order
	grep '  t6s/order$$' "$(source_dir)/build/neon-link.log" | sha256sum --quiet -c -
	mkdir -p t7s
	awk '
	    $$0=="wf_skip_dir_line_end_fast" || $$0=="wf_warp_inactive_if" {
	        if (seen[$$0]++) exit 1
	        saved[++n]=$$0; next
	    }
	    $$0=="wf_pp_update_ident_caches" {
	        if (n!=2 || anchors++) exit 1
	        print saved[1]; print saved[2]
	    }
	    { print }
	    END { if (n!=2 || anchors!=1) exit 1 }
	' t6s/order > t7s/order
	cmp <(sort t6s/order) <(sort t7s/order)
	cmp <(sed -n '/^wf_opt_driver_main$$/,$$p' t6s/order) <(sed -n '/^wf_opt_driver_main$$/,$$p' t7s/order)
	rc=0
	diff -U3 --label a/t6s/order --label b/t7s/order t6s/order t7s/order > t7s/order.patch || rc=$$?
	test "$$rc" = 1
	rc=0
	diff -U0 --label a/cand.order --label b/t7s/order "$(rec)release/cand.order" t7s/order > t7s/cand.patch || rc=$$?
	test "$$rc" = 1
	sha256sum t6s/order t7s/order t7s/order.patch t7s/cand.patch | tee t7s/order.sha256

t7-link: t7-order
	@sha256sum --quiet $(manifests_all) -c unstripped.sha256
	@$(MAKE) --no-print-directory -sf "$(t7_dir)t7s.mk" SYSROOT="$(sys)" verify-inputs
	test "$(words $(filter $(old_flag),$(link)))" = 1
	@$(MAKE) --no-print-directory -sf "$(t7_dir)t7s.mk" SYSROOT="$(sys)" $(t7_images)
	sha256sum --quiet $(manifests_all) -c unstripped.sha256
	sha256sum t7s/p*/buster-cc | tee t7s/t7s.sha256

# Identical objects, linker script, sysroot and flags as t6s/t5s — only symbol ordering file changes.
t7s/p%/buster-cc:
	mkdir -p $(@D)
	clang t4s/p$*/pad.o t5s/p$*/cc.o t5s/p$*/optimizer.o -o $@ \
	    $(subst $(old_flag),$(t7_flag),$(link)) -Wl,-T,"$(rec)release/cand.ld"
