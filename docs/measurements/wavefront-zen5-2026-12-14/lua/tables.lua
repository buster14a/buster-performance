local t = {}
for i=1,1000 do t[i]=(i*73)%177 end
table.sort(t)
print(table.concat(t,","))
