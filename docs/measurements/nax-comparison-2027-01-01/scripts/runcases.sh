# usage: runcases.sh CASES OUT NAME LINKER [ARGS...]
cases=$1; out=$2; name=$3; shift 3
mkdir -p $out
for d in $cases/*/; do
  c=$(basename $d); pie=$(awk -F'\t' '$1=="pie"{print $2}' $d/link.tsv); dbg=$(awk -F'\t' '$1=="debug"{print $2}' $d/link.tsv)
  a=""; [ "$pie" = 1 ] && a="-pie --no-dynamic-linker"; [ "$dbg" = 0 ] && a="$a --strip-debug"
  rm -f $out/$c.$name
  timeout 10 "$@" $a -static -e _start -o $out/$c.$name $d/[0-9]* > $out/$c.$name.log 2>&1
  echo "$c $name $? $(head -1 $out/$c.$name.log | sed "s#$cases/##g" | cut -c1-230)"
done
