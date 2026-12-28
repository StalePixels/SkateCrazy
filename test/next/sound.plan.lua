-- Asks for each sound, and for two at a time, and writes what goes to the AY.
local k = ...
local reg, log, on = 0, {}, false
reg_tap = k.ports:install_write_tap(0xfffd, 0xfffd, "ay reg", function(a, v) reg = v end)
val_tap = k.ports:install_write_tap(0xbffd, 0xbffd, "ay value", function(a, v) if on then log[#log + 1] = reg .. "=" .. v end end)
k.on(k.TITLE, 4000); k.wait(60)
local function ask(n) k.put("asked", n, k.get("asked_in") & 3); k.put("asked_in", (k.get("asked_in") + 1) & 255) end
for _, c in ipairs { { 1 }, { 2 }, { 3 }, { 4 }, { 5 }, { 6 }, { 7 }, { 2, 6 }, { 5, 3, 7 }, { 4, 4 } } do
  k.wait(80); log = {}; on = true
  for _, n in ipairs(c) do ask(n); k.wait(4) end
  k.wait(70); on = false
  k.write("ay_" .. table.concat(c, "_"), table.concat(log, "\n"))
end
