local function make(n) return function(i) n=n+i return n end end
local f,g=make(5),make(-2)
for i = 1, 50 do print(f(i),g(i*2)) end
