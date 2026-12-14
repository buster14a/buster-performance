local s = ("a1b22 c333d4444 "):rep(30)
print((s:gsub("(%a)(%d+)", function(x,y) return x:upper()..(y+3) end)):reverse())
