# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use from a release.mk build after check-layout, never for a timed link.
SHELL := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c
export LC_ALL := C
directory := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
layout ?= ./layout

.PHONY: test
test:
	@tmp="$$(mktemp -d ./rank-test.XXXXXXXX)"; \
	base="$(directory)"; \
	for side in cand pair; do \
	   profile=lean-profiles; optimizer=t4s; \
	   if test $$side = pair; then profile=paired-profile; optimizer=t4p; fi; \
	   file="$$base/$$profile/opt.order"; \
	   command=("$(layout)" t4s/p0/cc.o "$$optimizer/p0/optimizer.o" "$$base/lean-profiles/cc.order"); \
	   info=(src/buster/compiler/lex_api.h "$$base/../checks/static/ir-owners.txt" "$$base/template.ld"); \
	   echo "unchanged profile $$side"; \
	   "$${command[@]}" "$$file" "$${info[@]}" "$$tmp/$$side.order" "$$tmp/$$side.ld" src/buster/compiler/lex.c; \
	   for ext in ld order; do cmp "$$tmp/$$side.$$ext" "$$base/release/$$side.$$ext"; done; \
	   for name in wf_b1_sink_lower_fn wf_sink_decl_at_or_split_cold; do \
	      group=.text.wf_opt_b1_cold; functions=211; \
	      if test $$name = wf_sink_decl_at_or_split_cold; then group=.wf_opt_agg; functions=39; fi; \
	      for rank in 75 76; do \
	         stem="$$tmp/$$side-$$name-$$rank"; \
	         awk -v sym="$$name" -v rank="$$rank" \
	            '{a[NR]=$$0; if (index($$0,sym)) {n++;src=NR}} END {if(n!=1||src<rank)exit 1;for(i=1;i<=NR;i++){if(i==rank)print a[src];if(i!=src)print a[i]}}' \
	            "$$file" > "$$stem.profile"; \
	         "$${command[@]}" "$$stem.profile" "$${info[@]}" "$$stem.order" "$$stem.ld" src/buster/compiler/lex.c > "$$stem.log"; \
	         echo "$$side $$name to position $$rank"; \
	         grep -Fx "optimizer group $$group: $$functions functions, first rank $$rank, startup 0" "$$stem.log"; \
	         grep '^optimizer:' "$$stem.log"; \
	         if test $$rank = 76; then cmp "$$stem.ld" "$$base/release/$$side.ld"; fi; \
	         sha256sum "$$stem.ld" |sed "s@  $$tmp/@  @"; \
	      done; \
	   done; \
	done |tee "$$tmp/output"; \
	(cd "$$tmp"; sha256sum --quiet -c "$$base/rank-probes.sha256"); \
	cmp "$$tmp/output" "$$base/../checks/static/section-ranks.log"
