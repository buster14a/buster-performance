# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Project the verified singleton receipts in the same outer-round order as capture.c.
function require(ok) { if (!ok) { bad=1; exit 2 } }
BEGIN {
    OFS="\t"
    split("t4p t4s t5p t5s t6p t7s t6s",names)
    print "index","cycle","round","pad","slot","arm","copy","name","original_minflt"
}
/^# block / {
    pad=$6
    require($4=="O0" && $8=="s0-" pad && $9==1 && (pad==3168 || pad==3696))
    next
}
/^# slot / {
    c=$3; r=$4; s=$5; a=$6; copy=$7; n=4*c+r
    require(c>=0 && c<7 && r>=0 && r<4 && s>=0 && s<7)
    require(7*n+s==seen[pad]++ && copy==(c+r)%4)
    code=copy%2 ? "4352610" : "0162534"
    arm=(substr(code,s+1,1)+c+copy)%7
    require(names[arm+1]==a)
    require(getline==1 && $1==1 && $3==0 && $4>0)
    if (arm==5 || arm==(pad==3168 ? 3 : 1)) {
        row[n,pad,s]=a OFS copy OFS sprintf("a%02dc%02d",arm,copy) OFS $2
    }
}
END {
    require(!bad && seen[3168]==196 && seen[3696]==196)
    for (n=0;n<28;n++) {
        for (pad=3168;pad<=3696;pad+=528) {
            for(s=0;s<7;s++) {
                if ((n,pad,s) in row) print j++,int(n/4),n,pad,s,row[n,pad,s]
            }
        }
    }
    require(j==112)
}
