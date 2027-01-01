# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Run only on the unpacked scratch copy made by the offline Makefile.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
export LC_ALL := C
.PHONY: holds-check ranks-check damage

holds-check:
	@awk '
	    function require(ok){if(!ok){print FILENAME,FNR,"bad receipt" >"/dev/stderr";exit 2}}
	    FNR==1 {
	        require(!b || ended)
	        id=b<200?sprintf("A%03d",b):sprintf("P%03d",b-200)
	        require(FILENAME=="holds/"id".log")
	        end=(b==0?49:(b<200?47:43))
	        ended=0
	        b++
	    }
	    FNR==1 || FNR==end-12 {require($$0 ~ /^2027-01-01T.*\+00:00$$/ && $$0>last);last=$$0}
	    FNR==2 || FNR==end-11 {require($$1=="PSR" && $$5=="COMMAND")}
	    FNR==12 || FNR==end-1 {require(NF==5 && $$4~/^[0-9]+\/[0-9]+$$/)}
	    FNR==13 {require($$2=="codex-7187-6b382279:")}
	    FNR==14 {require($$0=="command make --no-print-directory -sf measure.mk acquire ID="id)}
	    FNR==15 {require($$0~/AMD Ryzen 7 9700X 8-Core Processor$$/)}
	    FNR==16 {require($$0=="0-9,11-15")}
	    FNR==17 {require($$0=="cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53")}
	    FNR==18 {require($$0=="Linux 6.18.50-2-lts x86_64")}
	    FNR==19 {require($$0=="glibc 2.44")}
	    FNR==end-13-(b<=200?5:3) {require($$0=="Postflight hashes verified")}
	    FNR==end {require($$0=="exit=0");ended=1}
	    FNR>end {require(0)}
	    END {require(b==230 && ended)}
	' holds/*.log
	# Match every block to its own five or three streams, including their order.
	for id in A{000..199} P{000..029}; do
	    sha256sum controller.sha256 checks/{t7s-O0.places,t7s-O2.places,origins.tsv}
	    if [[ $$id == A* ]]; then
	        for s in 0-0 0-3168 0-3696 2-1584 2-3696; do
	            echo "recorded s$$s at O$${s%-*} pad $${s#*-}, 196 children"
	        done
	    else
	        echo "recorded F+B+L at O0 pad 0, 1932 children"
	        echo "recorded F+B+L at O0 pad 3168, 2100 children"
	        echo "recorded F+B+L at O0 pad 3696, 2352 children"
	    fi
	    sha256sum records/"$$id"/*.log
	done | cmp - <(awk '/^[0-9a-f]+  / || /^recorded /' holds/*.log)
	echo 'Verified 230 consecutive lock receipts and 1,090 raw streams.'

ranks-check:
	@# Extract each target independently from raw data, including B at index 2.
	awk '
	    FNR==1 {split(FILENAME,parts,"/"); id=parts[2]; position=(substr(id,1,1)=="P")
	            level=substr($$4,2);pad=$$6;target=1}
	    $$2=="list"{slot=substr($$3,1,1)
	                target=(slot=="L"?(pad==3696?20:17):(slot=="B"?2:1))}
	    $$2=="slot" && !position{slot=$$6}
	    $$1==target{print id,level,pad,slot,$$2}
	' records/*/*.log | sort -k1,4 -k5,5n | awk '
	    {r=(NR-1)%28; if(!r)sum=0; sum+=$$5; if(r==13)lo=$$5; if(r==14)hi=$$5
	     if(r==27)print $$1,$$2,$$3,$$4,sum,lo,hi}
	    END{if(NR!=7270*28)exit 1}
	' >sorted
	awk 'NR>1 {print $$1,$$2,$$3,$$4,$$5,$$7,$$8}' ranks.tsv | sort -k1,4 | cmp - sorted
	echo 'Independent sums and sorts match all 7,270 rank pairs.'

damage:
	@# Only change the uncompressed scratch copy, after all checksums pass.
	mkdir corrupt
	reject() {
	    local path=$$1 expr=$$2 rc=0
	    cp "$$path" saved
	    sed -i "$$expr" "$$path"
	    ! cmp -s saved "$$path" || exit 1
	    attempt
	    mv saved "$$path"
	}
	attempt() {
	    local rc=0
	    mkdir "corrupt/$$count"
	    (cd "corrupt/$$count"
	     ln -s ../../{records,build,lists.sha256} .
	     ../../analyze holdout "$(parent)" >out 2>err) || rc=$$?
	    test "$$rc" = 2 && grep -q '^invalid screen:' "corrupt/$$count/err" || exit 1
	    count=$$((count+1))
	}
	count=0
	a=records/A000/00-s0-0.log
	p=records/P000/position-0.log
	reject "$$a" '1s/pad 0/pad 528/'
	reject "$$a" '1s/s0-0/s0-3168/'
	reject "$$a" '2s/23c73d/000000/'
	reject "$$a" '30s/t4p/t4s/'
	reject "$$a" '30s/ 0$$/ 3/'
	reject "$$a" '31s/\t0\t/\t1\t/'
	reject "$$a" '31s/[0-9]*$$/0/'
	reject "$$a" '32s/ino=/ino=9/'
	reject "$$a" '32s/prefix=00/prefix=E2/'
	reject "$$a" '32s/332/331/'
	reject "$$a" '32s/ptrs=12/ptrs=11/'
	reject "$$a" '33s/processes=1/processes=2/'
	# Coherent self and total counts. A third affected holdout block
	# must fail, as must any launcher major fault in the position study.
	reject "$$a" '34{s/self_majflt=0/self_majflt=1/;s/total_majflt=0/total_majflt=1/;}'
	reject "$$p" '33{s/self_majflt=0/self_majflt=1/;s/total_majflt=0/total_majflt=1/;}'
	reject "$$a" '34s/child_minflt=/child_minflt=9/'
	reject "$$a" '$$d'
	reject "$$a" '$$a unexpected'
	reject "$$p" '1s/position 0/position 1/'
	reject "$$p" '6s/F0-0/B0-0/'
	reject "$$p" '6s/23 /22 /'
	reject "$$p" '7s/t4p/t4s/'
	reject "$$p" '8s/\t0\t/\t1\t/'
	reject "$$p" '15s/\t0\t/\t1\t/'
	reject "$$p" 's/^# list B0-0/# list L0-0/'
	reject "$$p" 's/^# list L0-0/# list B0-0/'
	reject "$$p" '$$d'
	cp records/A001/00-s0-0.log saved
	cp "$$a" records/A001/00-s0-0.log
	attempt
	mv saved records/A001/00-s0-0.log
	grep -q 'reused inode' "corrupt/$$((count-1))/err"
	echo "Rejected $$count corruptions, including a duplicated block stream."
