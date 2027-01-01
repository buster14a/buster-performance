# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Regenerate both orders offline. Run from an empty directory.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
root := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
previous := $(abspath $(root)../../startup-00129-7187-2027-01-01)
release := $(abspath $(root)../../shared-lexer-readiness-7187-2027-01-01/build/release)

.PHONY: orders
orders:
	@(cd "$(previous)" && sha256sum --quiet -c "$(root)../pins.sha256")
	for side in pair cand; do
	    src="$(release)/$$side.order"
	    patch --batch --forward --fuzz=0 -s -o "$$side" "$$src" <"$(previous)/build/order.patch"
	    cmp <(sort "$$src") <(sort "$$side")
	    cmp <(sed -n '/^wf_opt_driver_main$$/,$$p' "$$src") <(sed -n '/^wf_opt_driver_main$$/,$$p' "$$side")
	    test "$$(grep -cx wf_opt_driver_main "$$side")" = 1
	    sed '/^wf_opt_driver_main$$/,$$d' "$$side" >"$$side.direct"
	    test "$$(wc -l < "$$side.direct")" = 2574
	    sha256sum "$$side" "$$side.direct"
	done
	cmp pair.direct cand.direct
	grep '  t6s/order$$' "$(previous)/build/neon-link.log" | sed 's@  t6s/order$$@  cand@' | sha256sum --quiet -c -
	sed -n 's/^+wf_/wf_/p' "$(previous)/build/order.patch" > selected
	test "$$(wc -l < selected)" = 11
	grep -B11 -x wf_register_define_lazy pair.direct | sed '$$d' | cmp selected -
	# Only the three private copies outside the two early optimizer regions.
	# Insert them just after the last of the eight already there.
	awk '
	    NR==FNR {wanted[$$1]=1;next}
	    {line[FNR]=$$0; last=FNR}
	    /^_ZL/ {
	        fn=substr($$1,4); size=fn+0; sub(/^[0-9]+/,"",fn); fn=substr(fn,1,size)
	        if(!(fn in wanted)) next
	        if(seen[fn]++)exit 1
	        if(fn=="wf_pp_update_ident_caches")anchor=FNR
	        if(fn~/^wf_(t1s_update_kind|t1s_lookup_ro|unregister_define)$$/){
	            moved[++n]=$$0; drop[FNR]=1
	        }else end=FNR
	    }
	    END {
	        if(length(seen)!=11 || anchor!=2650 || end!=anchor || n!=3)exit 1
	        for(i=1;i<=last;i++){
	            if(!(i in drop))print line[i]
	            if(i==anchor)for(j=1;j<=n;j++)print moved[j]
	        }
	    }
	' selected pair > tuned
	cmp <(sort pair) <(sort tuned)
	cmp <(head -2574 tuned) cand.direct
	sha256sum tuned
	rc=0
	diff -U0 --label a/pair.order --label b/pair.order "$(release)/pair.order" tuned >pair.patch || rc=$$?
	test "$$rc" = 1
	cmp <(sed '/^@@ -265/,$$d' pair.patch | tail -n +3) <(tail -n +3 "$(previous)/build/order.patch")
