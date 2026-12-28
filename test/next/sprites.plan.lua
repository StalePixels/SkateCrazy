-- What is in the shot of the rules is in the sprites, and the hardware shows it all.
local k = ...
k.start_level(tonumber(os.getenv("SKATE_LEVEL") or "2")); k.place(tonumber(os.getenv("SKATE_PLACE") or "440")); k.course(); k.wait(100)
local io = k.machine.devices[":maincpu"].spaces["io"]
local most, full, wrong, checks = 0, 0, 0, 0
io:read_u8(0x303b)
for i = 1, 500 do
  k.keys(i % 120 < 60 and "LQ" or "L"); k.wait(1)
  local a = k.bytes("attributes", 640); local n = 0
  for s = 33, 127 do if a:byte(s * 5 + 4) & 0x80 ~= 0 then n = n + 1 end end
  most = math.max(most, n)
  if io:read_u8(0x303b) & 2 ~= 0 then full = full + 1 end
end
k.say("most sprites of the course %d, of 95; frames with a full line %d", most, full)
k.check("no line is full", full == 0)
