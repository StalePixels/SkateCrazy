-- Pictures of a place: SKATE_LEVEL 0 to 3, SKATE_PLACE in half blocks.
local k = ...
local l, p = tonumber(os.getenv("SKATE_LEVEL")), tonumber(os.getenv("SKATE_PLACE"))
k.start_level(l); k.place(p); k.course(); k.keys(""); k.wait(60)
for i = 1, 3 do
  k.keys(i % 2 == 0 and "LQ" or "L"); k.wait(90); k.snap(("l%d_%d_%d"):format(l + 1, p, i))
end
k.say("shown %d missed %d", k.word("shown"), k.word("missed"))
