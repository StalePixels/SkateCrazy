-- The whole flow, by memory: three lives, the bonus, a name in the high scores,
-- the title again; then the menu after each level, and the ending.
local k = ...
k.course()
k.check("one player", k.get("two_players") == 0)
local function lives() return k.get("panel", 14) end
k.check("2 lives after the first", lives() == 2, tostring(lives()))
-- the end of a life: the rules lose it when the shock is over
local function die()
  local before = lives()
  k.put("appearing", 1); k.put("air_kind", 2); k.put("air", 9)
  k.wait(30)
end
die(); k.till(function() return lives() == 1 end, 600, "a life less")
k.wait(260); k.snap("second"); die(); k.till(function() return lives() == 0 end, 600, "the last life"); k.wait(260)
for i = 0, 6 do k.put("me", i == 1 and 5 or 0, 4 + i) end       -- 500000 points
k.put("me", 0x43, 31)                                            -- the first item is there
k.wait(12); die(); k.wait(60); k.snap("over"); k.wait(200); k.snap("bonus1"); k.wait(330); k.snap("bonus2")
k.say("score %s", k.bytes("panel", 7):gsub(".", function(c) return c:byte() end))
k.wait(120); k.snap("name"); k.keys("Q"); k.wait(8); k.keys(); k.wait(10)
for _ = 1, 3 do k.keys("M"); k.wait(12); k.keys(); k.wait(12) end
k.wait(150); k.snap("title")
k.say("best %s %s", k.bytes("high_names", 3), k.bytes("high_scores", 7):gsub(".", function(c) return c:byte() end))
k.check("best score", k.get("high_scores", 1) == 5)
