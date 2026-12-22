-- Training input for the profile: none of it is in the five measured scripts.
local function queens(n) local c, d1, d2, k = {}, {}, {}, 0; local function put(r) if r > n then k = k + 1 return end for i = 1, n do if not c[i] and not d1[r + i] and not d2[r - i + n] then c[i], d1[r + i], d2[r - i + n] = true, true, true; put(r + 1); c[i], d1[r + i], d2[r - i + n] = nil, nil, nil end end end put(1) return k end
local function words(t) local n = {} for w in t:gmatch("%a+") do n[w] = (n[w] or 0) + 1 end return n end
local text = string.rep("the quick brown fox jumps over the lazy dog and runs away ", 400)
local Acc = {} Acc.__index = Acc function Acc.new(b) return setmetatable({ b = b }, Acc) end function Acc:add(x) self.b = self.b + x return self end
local s = 0
for r = 1, 6 do s = s + queens(7) for w, c in pairs(words(text)) do s = s + #w * c end
  local t = {} for i = 1, 20000 do t[i] = (i * 7919) % 10007 end table.sort(t) s = s + t[100]
  local a = Acc.new(0) for i = 1, 60000 do a:add(i % 7) end s = s + a.b
  local parts = {} for i = 1, 3000 do parts[#parts + 1] = string.format("%d:%x", i, i * 3) end s = s + #table.concat(parts, ",")
  local co = coroutine.wrap(function() for i = 1, 5000 do coroutine.yield(i) end return 0 end) for i = 1, 5000 do s = s + co() end
  local x = 0.5 for i = 1, 100000 do x = 3.7 * x * (1 - x) end s = s + math.floor(x * 1000) end
print(s)
