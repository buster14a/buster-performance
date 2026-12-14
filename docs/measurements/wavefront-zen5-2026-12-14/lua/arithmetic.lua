local x = 0
for i = 1, 20000 do x = (x*131 + i*i - i//3) % 99991 end
print(x, string.format("%.6f", math.sqrt(x)))
