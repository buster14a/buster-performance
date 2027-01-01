# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Corrupt a temporary copy AFTER authenticating the published data. Require
# the reader's invalid-data exit (2), never a measured rejection (1).
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C

.PHONY: negative
negative:
	test -d "$(RECORD)" && test -x ./decide
	mkdir -p raw build
	cp "$(RECORD)"/build/{trial,frozen,layout}.sha256 build/
	cp "$(RECORD)"/lists.sha256 .
	cp "$(RECORD)"/raw/00-first-*.log raw/
	raw=raw/00-first-1584.log
	cp "$$raw" original
	reject() {
	    sed -E "$$2" original > "$$raw"
	    ! cmp -s original "$$raw" || exit 2
	    rc=0
	    ./decide 0 >mutant.tsv 2>error.log || rc=$$?
	    if [[ $$rc != 2 ]] || ! grep -Fq "$$3" error.log; then
	        cat error.log
	        echo "Wrong response to $$1"
	        exit 1
	    fi
	    echo "rejected $$1"
	}
	reject placement '1s/pad 1584/pad 3168/' '# block'
	reject image '2s/[0-9a-f]{64}$$/bad/' '# copy'
	reject slot '22s/slot 0 0 0/slot 0 1 0/' '# slot'
	reject order '22s/ t4p / t5s /' '# slot'
	reject copy '22s/0$$/2/' '# slot'
	reject missing '23d' 'child result'
	reject duplicate '23p' 'child result'
	reject major '23s/\t0\t/\t1\t/' 'child result'
	reject object '23s/[0-9]+$$/0/' 'child result'
	reject executable '25s/a00c00/a02c00/' 'VERIFY_START'
	reject inode '25s/ino=[0-9]+/ino=0/' 'VERIFY_START'
	reject mode '25s/prefix=E2/prefix=00/' 'VERIFY_START'
	reject pointers '25s/stack_ptrs=12/stack_ptrs=11/' 'VERIFY_START'
	reject bytes '25s/stack_bytes=341/stack_bytes=340/' 'VERIFY_START'
	reject list '25s/list_sha256=/list_sha256=0/' 'VERIFY_START'
	reject count '26s/processes=2/processes=1/' 'VERIFY_DONE'
	reject child-total '27s/child_minflt=[0-9]+/child_minflt=0/' 'RUSAGE'
	reject extra-image '18s/ t5s / t6s /' '# copy'
	reject candidate-image '14s/ t6s / t5s /' '# copy'
	reject extra-slot '46s/ t5s / t6s /' '# slot'
	reject extra-executable '49s/a04c00/a03c00/' 'VERIFY_START'
	reject extra-total '51s/child_minflt=[0-9]+/child_minflt=0/' 'RUSAGE'
	reject truncated '$$d' 'truncated row'
	reject appended '$$p' 'trailing data'
	cp original "$$raw"
	rc=0
	./decide 0 >clean.tsv || rc=$$?
	test "$$rc" = "$(EXPECTED)"
	cmp "$(RECORD)/checks/block-00.tsv" clean.tsv
	echo "restored original and reproduced block 0"
