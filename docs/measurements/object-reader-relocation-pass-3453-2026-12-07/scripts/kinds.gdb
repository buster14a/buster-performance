set pagination off
set confirm off
break runtime_import_kind
commands
silent
printf "kind %d\n", $esi
continue
end
run --units 1 --functions 400 > /dev/null
quit
