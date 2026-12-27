#!/bin/bash
# Summarize two independent generations and the completed verification run.
set -euo pipefail
export LC_ALL=C
here=$(dirname "$(realpath "$0")")
second=$(realpath "$2")
mkdir -p "$3"
dest=$(realpath "$3")
cd "$1"
cmp inputs.lock "$second/inputs.lock"
sha256sum --quiet -c inputs.lock
for sums in *.sha256; do sha256sum --quiet -c "$sums"; done
cp inputs.lock tokens.tsv translation.tsv reasons.tsv limits.txt "$dest"
# Omit the trailing tab on lines with no extra preprocessor flags for Git.
sed -E 's/\t$//' units.tsv > "$dest/units.tsv"
bash "$here/reject.sh" > "$dest/refusals.txt"

# Preserve one transcript hash per translation unit and a witness for every
# native comparison. This can be checked without committing the corpus.
(
    cd "$here"
    sha256sum Makefile *.c *.h *.sh sanity.bbb sanity.out ../spec/grammar.md
) > "$dest/programs.sha256"
sha256sum tmp/*.ref proof/*.got proof/*.ref > "$dest/outcomes.sha256"
for ref in tmp/*.ref; do
    base=${ref%.ref}
    for compiler in wf clang gcc ub; do cmp "$ref" "$base.test.$compiler.o.out"; done
    if [[ $base != tmp/edges && $base != tmp/sanity ]]; then
        awk '$3==0' "$ref" | cmp - "$base.normal"
        for compiler in wf clang gcc; do
            for arm in plain checked; do cmp "$base.normal" "$base.$arm.$compiler.o.out"; done
        done
    fi
done
{
    echo -e 'unit\tid\tfunction\tmatches\toutside_mapping\tundefined_in_C\ttraps\tfuel'
    while read -r u count; do
        awk 'FNR==NR{keep["b_"$2]=1;next} $1 in keep' "native/$u.ids" "tmp/$u.ref" | cmp - "proof/$u.ref"
        awk -v unit="$u" -v expected="$count" '
            FILENAME~/ids$/{id["b_"$2]=$1;++n; ordered[n]="b_"$2;next}
            FILENAME~/ref$/{if($3)status[$1,$2]=($3==4294967295?"fuel":"trap");next}
            {if(($1,$2) in status)bad=1;status[$1,$2]=$3}
            END{
                if(n!=expected)bad=1
                for(i=1;i<=n;++i){
                    f=ordered[i];m["ok"]=m["domain"]=m["undefined"]=m["trap"]=m["fuel"]=0
                    for(j=0;j<16;++j){
                        k=status[f,j]
                        if(k!="ok" && k!="domain" && k!="undefined" && k!="trap" && k!="fuel")bad=1
                        m[k]+=2^j
                    }
                    if(!m["ok"])bad=1
                    printf "%s\t%d\t%s\t%04x\t%04x\t%04x\t%04x\t%04x\n",unit,id[f],f,m["ok"],m["domain"],m["undefined"],m["trap"],m["fuel"]
                }
                exit bad+0
            }' "native/$u.ids" "proof/$u.ref" "proof/$u.got"
    done < native/list
} > "$dest/native.tsv"
{
    echo -e 'file\tfunctions\tFDEs\tbody_bytes\ttext_bytes\ttext_relocations\tELF_bytes'
    cat tmp/*.audit objects/*.audit
} > "$dest/objects.tsv"
awk -F'\t' 'NR==FNR{if(FNR>1){u[$1]=$2;n[$1]=$3}next}
    FNR>1{split($1,f,"[./]");set=f[1]=="tmp"?"all":f[2];arm=f[1]=="tmp"?f[3]:f[4]
        files[set,arm]++;fn[set,arm]+=$2;if($2!=$3)bad=1}
    END{split("orig plain checked",a," ");for(s in n)for(i in a)if(u[s]!=files[s,a[i]] || n[s]!=fn[s,a[i]]){print "incomplete",s,a[i];bad=1}
    exit bad+0}' translation.tsv "$dest/objects.tsv"
{
    echo -e 'test\tcases\tpass\ttrap\tfuel'
    for set in all edges sanity; do
        if [[ $set == all ]]; then refs=(tmp/[0-9]*.ref); else refs=(tmp/"$set".ref); fi
        awk -v name="$set" '{if(!$3)p++;else if($3==4294967295)f++;else t++}
           END{printf "%s\t%d\t%d\t%d\t%d\n",name,NR,p,t,f}' "${refs[@]}"
    done
    awk '{k[$3]++} END{printf "native normal returns %d, ok %d, domain %d, C UB %d\n",NR,k["ok"],k["domain"],k["undefined"]}' proof/*.got
    awk -F'\t' 'NR>1{n++;f+=$2;e+=$3}END{print "objects",n,"functions",f,"FDEs",e}' "$dest/objects.tsv"
    echo "two generations $(sha256sum inputs.lock)"
    tail -1 "$dest/refusals.txt"
    awk '/warning:/' tmp/*.log | sed -nr 's/^.*(\[-W.*\])$/\1/p' | sort | uniq -c
} > "$dest/checks.txt"
cat "$dest/checks.txt"
