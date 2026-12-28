-- Two players take turns, and the second goes on alone. Then pause and quit.
local k = ...
k.course(true); k.check("two players", k.get("two_players") == 1)
local function lives(p) return k.get("panel", 14 + p) end
local function die()
  local p, n = k.get("player"), lives(k.get("player"))
  k.put("appearing", 1); k.put("air_kind", 2); k.put("air", 9)
  k.till(function() return lives(p) ~= n or n == 0 end, 400, "a life less")
  if n == 0 then           -- the bonus, and a name in the high scores
    k.wait(700); for _ = 1, 4 do k.keys("M"); k.wait(12); k.keys(); k.wait(12) end
  end
  k.wait(330)
end
local order = {}
for i = 1, 3 do order[#order + 1] = k.get("player"); die(); order[#order + 1] = k.get("player"); if i < 3 then die() end end
k.check("turns", table.concat(order) == "010101", table.concat(order))
k.check("lives 0 and 0", lives(0) == 0 and lives(1) == 0, lives(0) .. " " .. lives(1))
