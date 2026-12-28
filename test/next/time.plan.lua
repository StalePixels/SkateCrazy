-- Pictures and lost frames during play, and the speed of the rules, in one place.
-- SKATE_LEVEL, SKATE_PLACE. SKATE_60: the video at 60 Hz.
local k = ...
if os.getenv("SKATE_60") then
  k.till(function() return k.time() > 7.5 end)
  local io = k.machine.devices[":maincpu"].spaces["io"]
  io:write_u8(0x243b, 5); io:write_u8(0x253b, io:read_u8(0x253b) | 4)
end
k.start_level(tonumber(os.getenv("SKATE_LEVEL") or "0")); k.place(tonumber(os.getenv("SKATE_PLACE")))
k.course(); k.wait(80)
local function passes() local n = 0; for i, v in ipairs { 600, 100, 10, 1 } do n = n + v * k.get("panel", 17 + i) end return n end
local s, m, t, p = k.word("shown"), k.word("missed"), k.time(), passes()
for i = 1, 8 do k.keys(i % 2 == 0 and "LQM" or "L"); k.wait(60) end
s, m, t, p = k.word("shown") - s, k.word("missed") - m, k.time() - t, passes() - p
k.say("60 Hz: %d. %d pictures, %d frames with none, %.2f passes a second", k.get("sixty"), s, m, p / t)
k.check("a picture on every frame", m == 0)
