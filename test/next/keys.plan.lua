-- Pause, a turn of the stick in the air, and quit.
local k = ...
k.start_level(3); k.course(); k.wait(100)      -- level 4 starts under the open sky
local t = function() return k.bytes("panel", 4, 18) end
k.tap("P", 20, 10); local a = t(); k.wait(100); k.check("pause stops the clock", a == t())
k.tap("P", 10, 40); k.check("P again goes on", a ~= t())
-- In a jump from a spring: the stick goes round, one direction joins the next.
k.put("appearing", 0); k.put("air_kind", 5); k.put("air", 1); k.put("skate_y", 50)
local n, spins = 0, 0
local ring = { "Q", "QL", "L", "LA", "A", "AH", "H", "HQ" }
-- eight parts of a turn, each for 1/70 of a second
k.live = function(t) return ring[math.floor(t * 70) % 8 + 1] end
for i = 1, 400 do
  k.wait(1)
  if i % 40 == 0 then k.put("air_kind", 5); k.put("air", 1); k.put("skate_y", 50) end
  if k.get("spin_step") ~= n then n = k.get("spin_step"); spins = spins + 1 end
end
k.live = false; k.keys(); k.check("the stick makes spins", spins > 3, tostring(spins))
k.wait(100); k.keys("P"); k.wait(12); k.keys(); k.wait(12); k.keys("Q"); k.wait(20); k.keys(); k.on(k.TITLE, 600); k.check("quit ends the game", true); k.snap("quit")
