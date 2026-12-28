-- How long the look for a turn takes: the reads of the keyboard port in a pass.
local k = ...
k.start_level(3); k.course(); k.wait(100)      -- level 4 starts under the open sky
local first, last, n, best = 0, 0, 0, 0
look_tap = k.ports:install_read_tap(0xbffe, 0xbffe, "looks", function(a, v)
  local t = k.time()
  if t - last > 0.004 then best = math.max(best, last - first); first = t end
  last = t; n = n + 1
end)
-- the program looks only in a jump from a spring
for _ = 1, 4 do k.put("appearing", 0); k.put("air_kind", 5); k.put("air", 1); k.put("skate_y", 50); k.wait(30) end
k.check("the look takes 11 to 13 ms", best > 0.011 and best < 0.013, ("%.1f ms"):format(best * 1000))
