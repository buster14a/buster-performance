local object = {}
object.__index = object
function object:update(step)
  self.n = (self.n * 7 + step) % 1000000007
  self.cost = self.cost + self.n // step + self.n / (step + 1)
  return self.n
end

local function compare(a, b)
  return a.n < b.n
end

local records = {}
for i = 1, 200 do
  records[i] = setmetatable({n = i, cost = 0}, object)
end
local checksum = 0
for round = 1, 9000 do
  for i, record in ipairs(records) do
    checksum = (checksum + record:update((round + i) % 31 + 1)) % 1000000007
  end
  if round % 25 == 0 then
    table.sort(records, compare)
    local text = table.concat({records[1].n, records[2].n, round}, ":")
    checksum = checksum + #text
  end
end
print(checksum)
