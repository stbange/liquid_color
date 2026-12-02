-- Count every executable line reported by the Lua VM for the loose studio script.
local file = assert(arg[1])
local chunk = assert(loadfile(file))
local expected, hit = {}, {}
local function lines(fn)
  for n in pairs(debug.getinfo(fn, "L").activelines) do expected[n] = true end
end
lines(chunk)
debug.sethook(function(_, n)
  if debug.getinfo(2, "S").source == "@" .. file then hit[n] = true end
end, "l")
local pack = chunk()
lines(pack.pressure)
assert(pack.api == 1 and #pack.nibs == 14 and #pack.inks == 13 and #pack.papers == 7)
for _, ink in ipairs(pack.inks) do assert(ink.color >= 0 and ink.color <= 2 and (ink.medium == "oil" and ink.values.oilDays > 0 or ink.medium == "acrylic" and ink.values.solids > 0 or ink.values.concentration > 0)) end
assert(pack.pressure(0, -70) == 0 and pack.pressure(1, 80) == 1)
assert(pack.pressure(.5, 0) == .5 and pack.pressure(.5, 50) > .5)
debug.sethook()
local total, count = 0, 0
for n in pairs(expected) do total = total + 1; if hit[n] then count = count + 1 end end
print(("Studio Lua unit lines %d/%d (%.2f%%)"):format(count,total,100*count/total))
assert(count/total >= .95)
