# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Verify the pre/post diagnostic receipts with no binaries or external fetch.
trace_stage := /home/david/buster-fast-bench/7187-neon-00162-6b38047
.PHONY: diagnostics layout
diagnostics: layout
	@tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	$(MAKE) --no-print-directory -s history | cmp - history.tsv
	$(MAKE) --no-print-directory -s positions | cmp - checks/positions.tsv
	$(MAKE) --no-print-directory -s distribution | cmp - checks/distribution.tsv
	for log in diag/holds/*.log; do
	    grep -q '^model name.*9700X' "$$log"
	    grep -Fq 'neon-7187-00162:' "$$log"
	    grep -Fxq 'Postflight hashes verified' "$$log"
	    test "$$(grep -cE '^ *PSR +%CPU' "$$log")" = 2
	    test "$$(tail -1 "$$log")" = exit=0
	    grep -E '^[0-9a-f]{64}  (trace|entries)/' "$$log"
	done | sort | cmp - <(sha256sum trace/*.log entries/*.log | sort)
	test "$$(find diag/holds -name '*.log' | wc -l)" = 6
	test "$$(find trace -name '*.log' | wc -l)" = 27
	test "$$(find entries -name '*.log' | wc -l)" = 9
	for file in entries/*.log; do
	    grep -qx 'STATUS 0' "$$file"
	    test "$$(grep -c '^HIT ' "$$file")" = 9
	    head -1 "$$file" | sed 's@  bins/@  @' | grep -Fxqf - build/{trial,layout,private}.sha256
	done
	awk 'NR>1 {
	    path="entries/00162-" $$1 "-" $$2 ".log"
	    hit="HIT " $$8 " " $$6 " " $$7
	    found=0
	    while ((getline s < path)>0)found+=(s==hit)
	    close(path)
	    if(found!=1 || length($$5)!=10 || substr($$5,1,2)!="e8")exit 1
	} END{if(NR!=19)exit 1}' branches.tsv
	$(CC) $(flags) trace.c -o "$$tmp/reader"
	for id in 00162 00129; do
	    echo "$(trace_stage)/wavefront-inputs/c-testsuite/tests/single-exec/$$id.c" | sha256sum | cut -c1-64
	done >"$$tmp/digests"
	mapfile -t digests <"$$tmp/digests"
	"$$tmp/reader" "$${digests[@]}" | cmp - events.tsv
	awk 'NR==1{next}
	    $$1=="00162.c" {
	        expect=13+($$3==0 || $$2=="t6s" || $$2=="t6p")
	        if($$9!=expect || $$12!=expect || $$13!=4 || $$14!=59 || $$15>2)exit 1
	        direct++
	    }
	    $$1=="00129.c" {
	        if($$12!=20 || $$13!=7 || $$14!=31)exit 1
	        opt++
	    }
	    {if($$7!=1 || $$8!=2)exit 1}
	    END{if(direct!=168 || opt!=48)exit 1}
	' events.tsv
	for a in t6s t7s; do
	    awk -v a="$$a" '$$1=="00129.c" && $$2==a' sites.tsv | cut -f3- >"$$tmp/$$a"
	done
	cmp "$$tmp/t6s" "$$tmp/t7s"
	awk '/^# image/{arm=$$3; pad=$$4} /^E D /{n[arm,pad,$$3]++}
	    END{for(k in n){split(k,a,SUBSEP);print a[1],a[2],a[3],n[k]}}
	' trace/00162-*.log | sort | cmp - <(awk 'NR>1{print $$1,$$2,$$3,$$4}' high.tsv | sort)
	echo 'Verified the original 504 counts, 216 perf launches, 18 call targets and all fixed address/IP sequences.'

layout:
	@tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	original=../shared-lexer-readiness-7187-2027-01-01/build/release/cand.order
	mkdir "$$tmp"/{t6s,t7s}
	patch -s --fuzz=0 -o "$$tmp/t6s/order" "$$original" <../startup-00129-7187-2027-01-01/build/order.patch
	patch -s --fuzz=0 -o "$$tmp/t7s/order" "$$tmp/t6s/order" <build/order.patch
	patch -s --fuzz=0 -o "$$tmp/direct" "$$original" <build/cand.patch
	cmp "$$tmp/direct" "$$tmp/t7s/order"
	(cd "$$tmp" && sha256sum --quiet -c "$(root)/build/orders.sha256")
	cmp <(sort "$$tmp/t6s/order") <(sort "$$tmp/t7s/order")
	awk '/^wf_(skip_dir_line_end_fast|warp_inactive_if)$$/{saved[++n]=$$0;next}
	     /^wf_pp_update_ident_caches$$/{if(n!=2)exit 1;print saved[1]; print saved[2]; k++}
	     {print} END{if(k!=1 || n!=2)exit 1}
	' "$$tmp/t6s/order" | cmp - "$$tmp/t7s/order"
	cmp build/before.sha256 build/after.sha256
	cmp <(cut -c67- build/before.sha256 | sort) <(cut -c67- build/neon-objects.sha256 | sort)
	cmp <(grep 'pad.o$$' build/before.sha256) <(grep 'pad.o$$' build/neon-objects.sha256)
	grep -E '  t[67]s/order$$' build/neon-receipt.txt | cmp - build/orders.sha256
	grep -E '  t7s/p[0-9]+/buster-cc$$' build/neon-receipt.txt | cmp - build/candidate.sha256
	grep -E '  (t7s/.*patch|diag/|trace/|entries/|holds/|checks/)' build/neon-receipt.txt |
	    sed -e 's@  t7s/@  build/@' -e 's@  holds/@  diag/holds/@' | sha256sum --quiet -c -
	cut -c67- build/before.sha256 | sort | cmp - <(printf '%s\n' t4s/p{0,528,1056,1584,2112,2640,3168,3696}/pad.o \
	    t5s/p{0,528,1056,1584,2112,2640,3168,3696}/{cc,optimizer}.o | sort)
	(cd build && sha256sum {before,after}.sha256) | sed 's@  @  t7s/@' | cmp - <(sed -n '4,5p' build/link.log)
	tail -8 build/link.log | cmp build/candidate.sha256 -
	cat build/{trial,frozen,layout,private,candidate}.sha256 | cut -c1-64 | sort -u >"$$tmp/images"
	test "$$(wc -l <"$$tmp/images")" = 56
	head -12 build/places.sha256 | cmp "$(prior)/build/places.sha256" -
	awk 'NR>1 {
	    if($$1!=528*int((NR-2)/4) || seen[$$1,$$2]++)exit 1
	    if($$2=="wf_warp_inactive_if" || $$2=="wf_skip_dir_line_end_fast"){
	        if($$6!="6c0000" || $$7!=($$1>=1056 || ($$1==528 && $$2=="wf_warp_inactive_if") ? "6d0000" : "6c0000"))exit 1
	    }else if($$2!="wf_warp_directive_line" && $$2!="wf_if_short")exit 1
	} END{if(NR!=33)exit 1}' build/changes.tsv
	echo 'Verified the two equivalent order patches, 24 before/after inputs, four moves per pad and 56 image hashes.'
