# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use a private, disposable copy after the original hashes have passed.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
.PHONY: negative
negative:
	@test -d "$(RECORD)" && test -x ./decide
	mkdir raw build
	cp "$(RECORD)"/build/{trial,frozen,layout,private}.sha256 build/
	cp "$(RECORD)"/{focus.tsv,lists.sha256} .
	cp "$(RECORD)"/raw/00-*.log raw/
	raw=raw/00-f0-0.log
	cp "$$raw" original
	reject() {
	    sed -E "$$2" original >"$$raw"
	    if cmp -s original "$$raw"; then echo "mutation ineffective: $$1"; exit 1; fi
	    rc=0
	    ./decide 0 >mutant.tsv 2>error.log || rc=$$?
	    if [[ $$rc != 2 ]] || ! grep -Fq "$$3" error.log; then
	        cat error.log
	        echo "Wrong response to $$1"
	        exit 1
	    fi
	    echo "rejected $$1"
	}
	# 24 copy rows followed by 168 slots of 23 children and 3 receipts.
	reject placement '1s/pad 0/pad 528/' '# block'
	reject group '1s/list f0-0/list f0-528/' '# block'
	reject level '1s/O0/O2/' '# block'
	reject list-header '1s/[0-9a-f]{64}/bad/' '# block'
	reject image '2s/[0-9a-f]{64}$$/bad/' '# copy'
	reject private-copy '18s/ t6p / t6s /' '# copy'
	reject candidate-copy '22s/ t6s / t6p /' '# copy'
	ino=$$(awk 'NR==2{print $$5}' original)
	reject duplicate-inode "18s/(t6p 0 )[0-9]+/\\1$$ino/" 'reused inode'
	reject row '26s/slot 0 0 0/slot 0 1 0/' '# slot'
	reject order '26s/ t4p / t5s /' '# slot'
	reject copy '26s/0$$/2/' '# slot'
	reject missing '27d' 'child result'
	reject duplicate '27p' 'child result'
	reject major '27s/\t0\t/\t1\t/' 'child result'
	reject minor '27s/\t[0-9]+\t/\t0\t/' 'child result'
	reject output '27s/[0-9]+$$/0/' 'child result'
	reject executable '50s/a00c00/a02c00/' 'VERIFY_START'
	reject inode '50s/ino=[0-9]+/ino=0/' 'VERIFY_START'
	reject mode '50s/prefix=00/prefix=E2/' 'VERIFY_START'
	reject argc '50s/argc=7/argc=8/' 'VERIFY_START'
	reject pointers '50s/stack_ptrs=12/stack_ptrs=11/' 'VERIFY_START'
	reject bytes '50s/stack_bytes=332/stack_bytes=330/' 'VERIFY_START'
	reject list '50s/list_sha256=/list_sha256=0/' 'VERIFY_START'
	reject count '51s/processes=23/processes=22/' 'VERIFY_DONE'
	reject child-total '52s/child_minflt=[0-9]+/child_minflt=0/' 'RUSAGE'
	reject own-major '52s/self_majflt=0/self_majflt=1/' 'RUSAGE'
	reject combined '52s/total_minflt=[0-9]+/total_minflt=0/' 'RUSAGE'
	reject candidate-slot '80s/ t6s / t6p /' '# slot'
	reject matched-slot '134s/ t6p / t5s /' '# slot'
	reject matched-exec '158s/a04c00/a05c00/' 'VERIFY_START'
	reject matched-total '160s/child_minflt=[0-9]+/child_minflt=0/' 'RUSAGE'
	reject end-count '$$s/^# end .*/# end 0/' '# end'
	reject truncated '$$d' 'truncated row'
	reject appended '$$p' 'trailing data'
	cp original "$$raw"
	for file in raw/00-f2-3696.log focus.tsv; do
	    cp "$$file" restore
	    if [[ $$file == focus.tsv ]]; then
	        sed '2p' restore >"$$file"
	        message="duplicate or out of order focus row"
	    else
	        sed -E "2s/(t4p 0 )[0-9]+/\\1$$ino/" restore >"$$file"
	        message="reused inode"
	    fi
	    rc=0
	    ./decide 0 >mutant.tsv 2>error.log || rc=$$?
	    test "$$rc" = 2
	    grep -Fq "$$message" error.log
	    echo "rejected $$file ($$message)"
	    cp restore "$$file"
	done
	rc=0
	./decide 0 >clean.tsv || rc=$$?
	test "$$rc" = "$(EXPECTED)"
	cmp "$(RECORD)/checks/block-00.tsv" clean.tsv
	echo "restored original and reproduced block 0"
