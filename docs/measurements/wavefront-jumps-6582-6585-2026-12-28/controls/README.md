# Isolating the long-list change

Cloud, same tools as the parent. The first implementation of the
last-crossing test (before changing the dead-code reader) and checkpoint
a5b0b7d51 after the VM changes agree byte for byte on all 70 objects in
objects.tsv. Each linked and ran. Only five outputs changed from the parent.
These are cc long-1-65527 and long-128, opt long-1-65526, long-1-65527
and long-128. The long back edge retains one copy. The optimizer keeps
some distinct code for the labeled block even without a copy.

The first RAD comparison found four changed bytes in lnk.o, digits in
the __TIME__ string. The rad-*.txt controls here add the two flags
'-D__TIME__="12:00:00"' and '-D__DATE__="Dec 28 2026"'. All six new
objects match an independent control build of the parent (oracle) with
only the length shortcut disabled, initializing back to false at
wf_list_again_cold and leaving the full scan intact. The four objects from
lnk and radbin_main also match the unmodified parent with the fixed
timestamps. The two hot functions lose 42 copies in each driver combined.

flash.txt records the cases from the independent correctness-only batch
261228-131940-b775 (DeepSeek / deepseek-v4.1-flash) checked by the
implementer on both drivers at that checkpoint. The default and
--tile-target 16 results were identical. The inputs were generated apart
from the project and run as supplied. The valid inputs link, run and
match parent object bytes. The refusals match the parent exit and
complete diagnostic bytes. The alias experiments in this batch write a
different field value between iterations, so their outputs serve only
as differential results. The project's init_again.c makes the stronger
order-independent check using a field whose value is the same each time.
