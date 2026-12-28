-- Gives the sticks of a file to the rules, one a pass, and writes the state after
-- each pass for same.py.
local k = ...
local f = assert(io.open(os.getenv("SKATE_STICKS"), "rb")); local sticks = f:read("a"); f:close()
local level, place = tonumber(os.getenv("SKATE_LEVEL") or "0"), nil
local n, log, on = 0, {}, false
local vars = { { "skate_x", 2 }, { "skate_y", 1 }, { "speed", 1 }, { "going_left", 1 }, { "facing_left", 1 }, { "air", 1 },
  { "air_kind", 1 }, { "hop", 1 }, { "ducking", 1 }, { "appearing", 1 }, { "going_back", 1 }, { "grounded", 1 }, { "scrolling", 1 },
  { "random_at", 2 }, { "me", 40 }, { "bodies", 120 }, { "coins", 40 }, { "things", 376 } }
local function state() local t = {}; for _, v in ipairs(vars) do t[#t + 1] = k.bytes(v[1], v[2]) end; return table.concat(t) end
local done = false
ask_tap = k.memory:install_write_tap(k.at.ask, k.at.ask, "ask", function(a, v)
  if v == 2 and on then done = true end                                 -- R_START: the next life
  if v ~= 3 or done then return end                                     -- R_BEGIN
  on = true
  log[#log + 1] = state()
  k.stick(sticks:byte(n + 1) or 0)
  n = n + 1
end)
k.start_level(level)
k.course(false, "2")
k.till(function() return done or n >= #sticks end, 9000, "the end of the sticks")
k.write("rom", k.pinesy.ram_read(0xc000, 0x4000))
k.write("log", table.concat(log)); k.say("%d passes, controls %d level %d", #log, k.get("controls"), k.get("level"))
