-- From level to level with the keys that the original has for it, to the ending.
local k = ...
k.course()
for l = 0, 3 do
  k.check("level " .. l + 1, k.get("level") == l)
  k.wait(30); k.keys("ETUO"); k.wait(20); k.keys()
  if l < 3 then k.on(k.NEXT) else k.wait(60) end
  if l < 3 then
    if l == 0 then k.snap("next") end
    k.put("shown", 0); k.put("shown", 0, 1); k.tap("2")
    k.till(function() return k.word("shown") > 5 end, 2500, "level " .. l + 2)
  end
end
k.wait(200); k.snap("ending"); k.tap("M", 10); k.on(k.TITLE, 900)
k.check("the title after the ending", k.get("level") == 0)
