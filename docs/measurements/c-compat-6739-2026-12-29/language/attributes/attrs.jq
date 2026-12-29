def names: (. // []) | map(.def) | join(",");
def dash: if . == null or . == "" then "-" else . end;
. as $d |
(["record","source","name","variety","namespace","version","allowInC","arguments","subjects","language_flags","target","arches","OS","object_format","spelling_restrictions","pragma_attribute","ignored","documentation"] | @tsv),
(.["!instanceof"].Attr[] as $id |
    $d[$id] as $a |
    (if ($a.Spellings|length)>0 then $a.Spellings[] | $d[.def] else {} end) as $s |
    ($a.Target.def // null) as $tg |
    (if $tg then $d[$tg] else {} end) as $t |
    [$id,($a["!locs"]|join(",")),$s.Name,$s.Variety,$s.Namespace,$s.Version,$s.AllowInC,
        ([$a.Args[]? | $d[.def] |
            select(.Fake!=1) | .Name+":"+(.["!superclasses"][-1] // "arg")+(if .Optional==1 then "?" else "" end)]|join(",")),
        (if $a.Subjects then $d[$a.Subjects.def].Subjects|names else null end),
        ($a.LangOpts|names),$tg,(($t.Arches // [])|join(",")),(($t.OSes // [])|join(",")),(($t.ObjectFormats // [])|join(",")),
        ($a.TargetSpecificSpellings|names),$a.PragmaAttributeSupport,$a.Ignored,($a.Documentation|names)]
    |map(dash)|@tsv)
