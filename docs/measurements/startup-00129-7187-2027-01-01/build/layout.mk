# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use the directive trial's verified build directory. No compile rule is
# invoked. The two sets of entry probes must independently select the same set.
layout_dir := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
base := $(abspath $(layout_dir)../../directive-helpers-7187-2027-01-01)
include $(base)/build/sysroot.mk
orig := $(rec)release/cand.order
old_flag := -Wl,--symbol-ordering-file=$(app)/cc.order
new_flag := -Wl,--symbol-ordering-file=../t6s/order
images := $(foreach p,$(pads),t6s/p$(p)/buster-cc)
.NOTPARALLEL:
.PHONY: layout verify-layout
layout:
	@sha256sum --quiet -c "$(base)/build/frozen.sha256" -c "$(base)/build/trial.sha256" -c unstripped.sha256
	@$(MAKE) --no-print-directory -sf "$(layout_dir)layout.mk" SYSROOT="$(sys)" verify-inputs
	cmp "$(orig)" trial/$(app)/cc.order
	cmp src/buster/app/cc.ld trial/$(app)/cc.ld
	mkdir t6s
	for p in 1584 3696; do \
	    awk '$$1=="HIT" && $$2~/^6[abc][0-9a-f]+$$/ {print $$4}' "$(layout_dir)../entries/t5s-$$p.log" | sort -u > t6s/hits-$$p; \
	done
	cmp t6s/hits-1584 t6s/hits-3696
	test "$$(wc -l < t6s/hits-1584)" = 11
	awk 'NR==FNR{move[$$1]=1;next} $$1 in move{saved[++n]=$$0;next} \
	     $$0=="wf_register_define_lazy"{if(n!=11) exit 1; for(i=1;i<=n;i++)print saved[i]; anchors++} \
	     {print} END{if(anchors!=1 || n!=11) exit 1}' t6s/hits-1584 "$(orig)" > t6s/order
	cmp <(sort "$(orig)") <(sort t6s/order)
	@rc=0; diff -U0 --label a/cand.order --label b/cand.order "$(orig)" t6s/order > t6s/order.patch || rc=$$?; test "$$rc" = 1
	@test "$(words $(filter $(old_flag),$(link)))" = 1
	@$(MAKE) --no-print-directory -sf "$(layout_dir)layout.mk" SYSROOT="$(sys)" $(images)
	sha256sum t6s/p*/buster-cc > t6s/layout.sha256
	sha256sum --quiet -c "$(base)/build/frozen.sha256" -c "$(base)/build/trial.sha256" -c unstripped.sha256
	sha256sum t6s/order
	cat t6s/layout.sha256

t6s/p%/buster-cc:
	mkdir -p $(@D)
	cd trial && clang ../t4s/p$*/pad.o ../t5s/p$*/cc.o ../t5s/p$*/optimizer.o -o ../$@ \
	    $(subst $(old_flag),$(new_flag),$(link)) -Wl,-T,"$(rec)release/cand.ld"

verify-layout:
	cmp t6s/order.patch "$(layout_dir)order.patch"
	cmp t6s/layout.sha256 "$(layout_dir)layout.sha256"
	sha256sum --quiet -c "$(layout_dir)layout.sha256" -c unstripped.sha256
