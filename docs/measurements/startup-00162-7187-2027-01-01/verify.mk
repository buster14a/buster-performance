# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Included by Makefile. A successful replay means the verdict reproduced.
# REQUIRE_PASS=1 additionally fails the command for a measured rejection.
.PHONY: replay integrity receipts screen
replay: integrity freeze receipts diagnostics screen

integrity:
	@sha256sum --quiet -c SHA256SUMS
	find . -type f ! -path ./SHA256SUMS -printf '%P\n' | sort | cmp - <(cut -c67- SHA256SUMS)
	echo "Verified $$(wc -l < SHA256SUMS) published files."

receipts:
	@tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	(cd checks && sha256sum --quiet -c ../build/places.sha256)
	sed -e '1,2d' -e 's@  tools/hold$$@  hold@' -e 's@  tools/places-script$$@  ../shared-lexer-7187-2027-01-01/tools/places@' \
	    -e 's@  planned.sha256$$@  lists.sha256@' checks/controller.sha256 | sha256sum --quiet -c -
	test "$$(wc -l <checks/controller.sha256)" = 19
	test ! -s queue/block-00.outer
	{ sha256sum checks/controller.sha256 | sed 's@  checks/@  @'
	  sha256sum lists.sha256 sources.sha256 probes.sha256 build/{candidate,frozen,layout,places,private,trial}.sha256 checks/*.places
	} | cmp checks/hardware.sha256 -
	for arm in t4p t4s t5p t5s t6p t6s t7s; do
	    case $$arm in t4*) sums=frozen;; t5*) sums=trial;; t6p) sums=private;; t6s) sums=layout;; t7s) sums=candidate;; esac
	    for mode in 0 2; do
	        record=checks/$$arm-O$$mode.places
	        for pad in 0 528 1056 1584 2112 2640 3168 3696; do
	            grep -F "  $$arm/p$$pad/buster-cc" "build/$$sums.sha256"
	        done | cmp - <(head -8 "$$record")
	        n=7
	        if [[ $$mode == 2 ]]; then n=10; fi
	        test "$$(grep -c '^placement\[' "$$record")" = 8
	        tail -1 "$$record" | grep -q "^check-placements: PASS (8 binaries, $$n/$$n symbols have 8 distinct addr"
	    done
	done
	# Independently check positions and ordered pairs for each measured design.
	for f in raw/00-s0-0.log raw/01-f0-0.log; do
	    arms=7
	    if [[ $$f == raw/01* ]]; then
	        if grep -qx 'STOP block-00' checks/block-00.verdict; then break; fi
	        arms=6
	    fi
	    awk -v arms="$$arms" '
	    /^# slot/ {
	        k=$$7; a=$$6; p=$$5; r=4*$$3+$$4
	        if(seen[r,a]++ || p<0 || p>=arms || k<0 || k>3)exit 1
	        arm[a]=1; per[a,k]++; counts[a,p]++; pos[r,a]=p
	        if(r<4*arms && triple[a,k,p]++)exit 1
	        if(p>0)near[last,a]++
	        last=a; n++
	    }
	    END {
	        if(length(arm)!=arms || n!=28*arms)exit 1
	        for(a in arm){
	            for(k=0;k<4;k++)if(per[a,k]!=7)exit 1
	            for(p=0;p<arms;p++)if(counts[a,p]<4 || counts[a,p]>int(27/arms)+1)exit 1
	            for(b in arm)if(a!=b){
	                before=0
	                for(i=0;i<28;i++)before+=pos[i,a]<pos[i,b]
	                if(before!=14 || near[a,b]<4 || near[a,b]>int(27/arms)+1)exit 1
	            }
	        }
	    }
	' "$$f"
	done
	echo 'Verified the fourteen placement checks, positions, copies and ordered pairs.'

screen:
	@tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	$(CC) $(flags) decide.c -o "$$tmp/decide"
	for b in 0 1; do
	    id=$$(printf '%02d' "$$b")
	    base="checks/block-$$id"
	    log="holds/block-$$id.log"
	    grep -Fq 'neon-7187-852d003f:' "$$log"
	    grep -q '^model name.*9700X' "$$log"
	    test "$$(grep -cE '^ *PSR +%CPU' "$$log")" = 2
	    grep -Fxq "command make --no-print-directory -sf measure.mk acquire BLOCK=$$b" "$$log"
	    grep -Fxq 'cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53' "$$log"
	    grep -Fxq 'Verified 56 images, 221 inputs, two probes and the controller' "$$log"
	    grep -Fxq 'Postflight hashes verified' "$$log"
	    test "$$(tail -1 "$$log")" = exit=0
	    grep -E '^[0-9a-f]{64}  (controller|lists)\.sha256$$' "$$log" | cmp - <(head -2 checks/hardware.sha256)
	    grep -E '^[0-9a-f]{64}  (raw|checks)/' "$$log" | cmp - "$$base.sha256"
	    sha256sum raw/"$$id"-*.log "$$base.tsv" "$$base.verdict" | cmp "$$base.sha256" -
	    awk -v b="$$b" '/^# block/{print "recorded " $$8 " at " $$4 " pad " $$6 ", " (b ? 168 : 196)*$$9 " children"}' raw/"$$id"-*.log | sort |
	        cmp - <(grep '^recorded ' "$$log" | sort)
	    rc=0
	    "$$tmp/decide" "$$b" > "$$tmp/block" || rc=$$?
	    [[ $$rc == 0 || $$rc == 1 ]] || exit "$$rc"
	    cmp "$$base.tsv" "$$tmp/block"
	    if [[ $$b == 0 ]]; then
	        first=$$rc
	        test "$$(wc -l <"$$tmp/block")" = 6
	        tail -n +2 "$$tmp/block" | cut -f2-4 | cmp - <(tail -n +2 slice.tsv)
	    else
	        test "$$(wc -l <"$$tmp/block")" = 351
	        tail -n +2 "$$tmp/block" | cut -f2-4 | cmp - <(tail -n +2 focus.tsv | cut -f1-3)
	    fi
	    $(MAKE) --no-print-directory -sf copies.mk BLOCK="$$b" | cmp - "checks/copies-$$id.tsv"
	    if [[ $$rc == 1 ]]; then
	        echo "STOP block-$$id" | cmp - "$$base.verdict"
	        cmp STOP "$$base.verdict"
	        grep -Fxq "STOP block-$$id" "$$log"
	        test ! -e PASS
	        break
	    fi
	    echo "PASS block-$$id" | cmp - "$$base.verdict"
	    grep -Fxq "PASS block-$$id" "$$log"
	done
	if [[ $$rc == 0 ]]; then
	    test ! -e STOP
	    grep -Fxq 'PASS 5 slice and 350 focus' PASS
	fi
	test "$$(find raw -type f | wc -l)" = "$$((5+16*b))"
	test "$$(find holds -type f | wc -l)" = "$$((b+1))"
	test "$$(find checks -type f -name 'block-*' | wc -l)" = "$$((3*(b+1)))"
	test "$$(find checks -type f -name 'copies-*' | wc -l)" = "$$((b+1))"
	echo "Verified $$((5+350*b)) per-file decisions and $$((980+58800*b)) children under the 9700X lock."
	$(MAKE) --no-print-directory -sC "$$tmp" -f "$(root)/negative.mk" RECORD="$(root)" EXPECTED="$$first" >"$$tmp/negative.log"
	cmp checks/negative.log "$$tmp/negative.log"
	echo 'Rejected 36 corruptions. Reproduced the original table after restoring the inputs.'
	if [[ $$b == 1 ]]; then
	    mkdir "$$tmp/tables"
	    $(MAKE) --no-print-directory -sf tables.mk OUT="$$tmp/tables"
	    diff -r summary "$$tmp/tables"
	    echo 'Reproduced all per-control, per-placement and increase tables.'
	else
	    test ! -e summary
	fi
	if [[ $$rc == 1 ]]; then
	    echo "Reproduced STOP at block-$$id. No later block present."
	else
	    echo 'Reproduced PASS on all fault blocks.'
	fi
	if [[ "$(REQUIRE_PASS)" == 1 ]]; then exit "$$rc"; fi
