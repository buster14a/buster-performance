def dash: if . == null or . == "" then "-" else . end;
. as $d |
if $kind=="group" then
(["record","source","name","category","subgroups"]|@tsv),
(.["!instanceof"].DiagGroup[] as $id | $d[$id] as $g |
    [$id,($g["!locs"] | join(",")),$g.GroupName,$g.CategoryName,
     ([$g.SubGroups[]? | .def] | join(","))] | map(dash)|@tsv)
else
(["record","source","component","class","default","group","name","category","system_header","system_macro","no_werror"]|@tsv),
(.["!instanceof"].Diagnostic[] as $id | $d[$id] as $v | $v.Group.def as $g |
    [$id,($v["!locs"] | join(",")),$v.Component,$v.Class.def,$v.DefaultSeverity.def,$g,
        (if $g then $d[$g].GroupName else null end),$v.CategoryName,$v.ShowInSystemHeader,$v.ShowInSystemMacro,$v.WarningNoWerror] | map(dash)|@tsv)
end
