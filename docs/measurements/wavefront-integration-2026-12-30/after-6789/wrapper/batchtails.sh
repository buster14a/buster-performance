set -eu
cd "$WORK"/warp-vfs
for file in warm cold;do
 if test "$file" = warm;then echo '#define OUTER 1
#define WARM_0' >warm.c;else echo '#define OUTER 0' >cold.c;fi
 echo "#include \"outer.h\"
int result_$file;" >>"$file.c"
done
for line in 'elifdef' 'elifndef' 'elifdef YES extra' 'elifndef NO extra';do
 {
 echo '#if OUTER + 0'
 for n in 0 1 2 3;do
 printf '#ifdef WARM_%d\nint item_%d;%112s\n#endif\n' "$n" "$n" ''
 done
 printf '#%s\n#endif\n' "$line"
 } > outer.h
 for app in "$@"; do
  for cases in 'warm.c' 'cold.c' 'warm.c cold.c' 'warm.c warm.c cold.c';do
    echo "$app $line $cases"
    rc=0
    "../$app" -std=c17 -c $cases >reason 2>&1 || rc=$?
    echo "$rc $(tr '\n' ' ' <reason)"
  done
 done
done
