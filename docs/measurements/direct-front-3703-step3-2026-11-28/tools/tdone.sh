#!/bin/bash
# tdone.sh OUTDIR FILE [tokdump options...]: FILE's token stream by head (default step and steps 1, 2, 3 and 7) and by
# base, each without address randomization (a loop keyword's place in an included file is its address's low bits).
# Whole streams compare byte for byte; a unit both leave compares equal whatever was emitted before (the reasons'
# texts are noted where they differ); one side leaving alone is a mismatch.
D=/scratch/dev
out=$1; f=$2; shift 2
k=$(printf '%s' "$f" | sha1sum | cut -c1-16)
d=$out/$k; mkdir -p "$d"
setarch x86_64 -R $D/tokdump-oracle "$@" "$f" > "$d/base.tok" 2>/dev/null; bs=$?
setarch x86_64 -R $D/tokdump-head "$@" "$f" > "$d/head.tok" 2>/dev/null; hs=$?
st=
note=
[ "$hs" = 0 ] || st="headstatus$hs"
[ "$bs" = 0 ] || st="$st basestatus$bs"
hb=$(tail -n 1 "$d/head.tok" | cut -d' ' -f4-)
bb=$(tail -n 1 "$d/base.tok" | cut -d' ' -f4-)
if [ "$hb" = "-" ] && [ "$bb" = "-" ]; then
  cmp -s "$d/head.tok" "$d/base.tok" || st="$st stream"
elif [ "$hb" != "-" ] && [ "$bb" != "-" ]; then
  [ "$hb" = "$bb" ] || note="reason[$hb | $bb]"
else
  st="$st leaves[$hb | $bb]"
fi
for step in 1 2 3 7; do
  setarch x86_64 -R $D/tokdump-head --step $step "$@" "$f" > "$d/step.tok" 2>/dev/null || st="$st step${step}status"
  sb=$(tail -n 1 "$d/step.tok" | cut -d' ' -f4-)
  if [ "$hb" = "-" ] && [ "$sb" = "-" ]; then
    cmp -s "$d/head.tok" "$d/step.tok" || st="$st step$step"
  elif [ "$hb" != "$sb" ]; then
    st="$st step${step}leaves[$sb]"
  fi
done
printf '%s\t%s\t%s\t%s\n' "${st:-same}" "$hb" "$note" "$f" >> "$out/all.tsv"
if [ -z "$st" ]; then
  rm -f "$d/base.tok" "$d/head.tok" "$d/step.tok"
  rmdir "$d"
fi
exit 0
