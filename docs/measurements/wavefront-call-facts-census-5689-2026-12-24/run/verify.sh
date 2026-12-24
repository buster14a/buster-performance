#!/bin/bash
# verify.sh W: every arm's programs write the same output as clang's; the checking builds (k) trap where a fact is false
R=$1/rt; cd $R
link() { mkdir -p run/$1; (cd coff && ../prog/$1.link.$2 /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /MACHINE:X64 /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:../run/$1/out.exe /PDB:../run/$1/out.pdb @objs.rsp > ../run/$1/link.log 2>&1; echo "$1 $2 link exit $? $(cat ../run/$1/out.exe ../run/$1/out.pdb | sha256sum | cut -c1-12)"); }
rad() { mkdir -p run/$1; prog/$1.rad.$2 --rdi radbin_c0g --out:run/$1/x.rdi --thread_count:1 > /dev/null 2>&1; echo "$1 $2 rad exit $? $(sha256sum < run/$1/x.rdi | cut -c1-12)"; }
st() { mkdir -p run/$1; (cd run/$1; ../../prog/$1.st.$2 --size 25 --verify --testset main > st.log 2>&1; echo "$1 $2 st exit $? $(grep -v 'TOTAL\|\.[0-9][0-9][0-9]s$' st.log | sha256sum | cut -c1-12) $(grep -i verif st.log | head -1)"); }
for a in c n d b s k; do for p in 0 16; do [ -e prog/$a.link.$p ] || continue; (link $a $p; rad $a $p; st $a $p) & [ $p = 16 ] && wait; done; wait; done
