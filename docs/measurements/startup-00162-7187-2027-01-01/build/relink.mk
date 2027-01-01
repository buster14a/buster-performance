# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use the verified f9debacd24 build directory. This recipe only links.
trial_dir := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
previous := $(abspath $(trial_dir)../../startup-00129-7187-2027-01-01)
include $(previous)/build/layout.mk
candidate_flag := -Wl,--symbol-ordering-file=../t7s/order
candidate_bins := $(foreach p,$(pads),t7s/p$(p)/buster-cc)
old_sums := $(addprefix -c ,$(addprefix $(trial_dir),frozen.sha256 trial.sha256 layout.sha256 private.sha256))
.NOTPARALLEL:
.PHONY: relink verify
relink:
	@sha256sum --quiet $(old_sums) -c unstripped.sha256
	@$(MAKE) --no-print-directory -sf "$(trial_dir)relink.mk" SYSROOT="$(sys)" verify-inputs
	@mkdir t7s
	patch -s --fuzz=0 -o t7s/order t6s/order <"$(trial_dir)order.patch"
	patch -s --fuzz=0 -o t7s/from-original "$(orig)" <"$(trial_dir)cand.patch"
	cmp t7s/from-original t7s/order
	cmp <(sort t6s/order) <(sort t7s/order)
	sha256sum t6s/order t7s/order | cmp - "$(trial_dir)orders.sha256"
	test "$(words $(filter $(old_flag),$(link)))" = 1
	sha256sum t4s/p*/pad.o t5s/p*/{cc,optimizer}.o >t7s/before.sha256
	test "$$(wc -l < t7s/before.sha256)" = 24
	@$(MAKE) --no-print-directory -sf "$(trial_dir)relink.mk" SYSROOT="$(sys)" $(candidate_bins)
	sha256sum t4s/p*/pad.o t5s/p*/{cc,optimizer}.o >t7s/after.sha256
	cmp t7s/before.sha256 t7s/after.sha256
	sha256sum --quiet $(old_sums) -c unstripped.sha256
	sha256sum t7s/{before,after}.sha256
	sha256sum t7s/p*/buster-cc | tee t7s/candidate.sha256

# Same as t6s/p%/buster-cc in layout.mk except for the ordering file and output.
t7s/p%/buster-cc:
	mkdir -p $(@D)
	cd trial && clang ../t4s/p$*/pad.o ../t5s/p$*/cc.o ../t5s/p$*/optimizer.o -o ../$@ \
	    $(subst $(old_flag),$(candidate_flag),$(link)) -Wl,-T,"$(rec)release/cand.ld"

verify:
	cmp t7s/candidate.sha256 "$(trial_dir)candidate.sha256"
	sha256sum --quiet $(old_sums) -c "$(trial_dir)candidate.sha256" -c unstripped.sha256 -c t7s/before.sha256 -c t7s/after.sha256
