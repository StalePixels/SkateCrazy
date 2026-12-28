-- Runs in the Next, as a probe of pinesy-harness. It runs a plan: a Lua file that
-- presses keys and reads the program's variables, by the names in the link map.
--   SKATE_MAP   the link map of the NEX
--   SKATE_PLAN  the plan
--   SKATE_OUT   a folder for what the plan writes
-- A plan runs as a coroutine. What it can call is in `kit`.
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local screen = m.screens[":screen"] or select(2, next(m.screens))
local ram = emu.item(m.devices[":ram"].items["0/m_pointer"])
local at, bank_of = {}, {}
for l in io.lines(os.getenv("SKATE_MAP")) do
    local n, a = l:match("^_(%w[%w_]*)%s+= %$(%x+)")
    if n then at[n] = tonumber(a, 16); bank_of[n] = tonumber(l:match(", BANK_(%d+),")) end
end
local held, sticks = {}, 0
local rows = { "cZXCV", "ASDFG", "QWERT", "12345", "09876", "POIUY", "eLKJH", "sSMNB" }
local kit
port_tap = ports:install_read_tap(0x00fe, 0xfffe, "keys", function(a, v)
    if a & 0xff ~= 0xfe then return end
    if kit.live then kit.keys(kit.live(m.time:as_double())) end
    local bits = 0
    for i = 0, 7 do
        if (a >> 8) & (1 << i) == 0 then bits = bits | (held[i] or 0) end
    end
    return (v | 0x1f) & ~bits
end)
stick_tap = ports:install_read_tap(0x001f, 0xff1f, "stick", function(a, v)
    if a & 0xff == 0x1f then return sticks end
end)
kit = {}
kit.live = false        -- a function of the time that gives the keys, at any point of a frame
function kit.keys(s)
    held = {}
    for c in (s or ""):gmatch(".") do
        for i, r in ipairs(rows) do
            local p = r:find(c, 1, true)
            if p then held[i - 1] = (held[i - 1] or 0) | (1 << (p - 1)) end
        end
    end
end
-- STICK_* of rules.h, as the joystick port has them
function kit.stick(n)
    sticks = (n & 8 ~= 0 and 1 or 0) | (n & 16 ~= 0 and 2 or 0) | (n & 2 ~= 0 and 4 or 0) | (n & 4 ~= 0 and 8 or 0) | (n & 1 ~= 0 and 16 or 0)
end
-- a variable of a 16K bank is read from the RAM, so the bank need not be in place
local function place(n)
    local a = at[n] or error("no variable " .. n)
    if bank_of[n] then return bank_of[n] * 0x4000 + (a & 0x3fff), true end
    return a & 0xffff, false
end
function kit.bytes(n, len, o)
    local a, far = place(n)
    a = a + (o or 0)
    if far then return pinesy.ram_read(0x40000 + a, len) end
    local t = {}
    for i = 0, len - 1 do t[#t + 1] = string.char(mem:read_u8((a + i) & 0xffff)) end
    return table.concat(t)
end
function kit.get(n, o) return kit.bytes(n, 1, o):byte() end
function kit.word(n, o) local b = kit.bytes(n, 2, o); return b:byte(1) | b:byte(2) << 8 end
function kit.put(n, v, o)
    local a, far = place(n)
    if far then ram:write(0x40000 + a + (o or 0), v) return end
    mem:write_u8(a + (o or 0), v)
end
function kit.page(p, len, o) return pinesy.ram_read(0x40000 + p * 0x2000 + (o or 0), len) end
function kit.wait(n) for _ = 1, n or 1 do coroutine.yield() end end
function kit.till(f, n, what)
    for _ = 1, n or 3000 do if f() then return true end coroutine.yield() end
    print("harness: expect " .. (what or "a condition") .. " DIFFERENT never")
    error("stop")
end
function kit.tap(s, a, b) kit.keys(s); kit.wait(a or 6); kit.keys(); kit.wait(b or 6) end
function kit.snap(name) screen:snapshot(os.getenv("SKATE_OUT") .. "/" .. name .. ".png") end
function kit.write(name, s)
    local f = assert(io.open(os.getenv("SKATE_OUT") .. "/" .. name, "wb"))
    f:write(s); f:close()
end
function kit.say(...) print("harness: say " .. string.format(...)) end
function kit.check(what, ok, more) print("harness: expect " .. what .. (more and " " .. more or "") .. (ok and " MATCH" or " DIFFERENT")) end
kit.time = function() return m.time:as_double() end
kit.pc = function() return cpu.state["PC"].value end
kit.reg = function(n) return cpu.state[n].value end
kit.pinesy, kit.machine, kit.memory, kit.ports, kit.at, kit.bank_of = pinesy, m, mem, ports, at, bank_of
-- a new game starts at this level, 0 to 3
function kit.start_level(n)
    level_tap = mem:install_write_tap(at.level, at.level, "level", function(a, v) if v == 0 then return n end end)
end
-- each life from now on starts at this place of the map, in half blocks, or at
-- the start of the column that it is in
function kit.place(half)
    place_tap = mem:install_write_tap(at.ask, at.ask, "place", function(a, v)
        if v ~= 2 or not half then return end           -- R_START
        local map = pinesy.ram_read(0x40000 + 72 * 0x2000 + 0x100, 2816)
        local i, h, n = 4, map:byte(2) & 15, 0
        while n * 2 < half do
            i = i + h + 1; n = n + 1
            local c = map:byte(i + 1)
            if c == 0xfe then return end
            if c == 0xff then h = map:byte(i + 2) & 15; i = i + 4 end
        end
        for p = 0, 1 do
            local b = p * 40
            kit.put("players", (i - 4) * 2 & 255, b); kit.put("players", (i - 4) * 2 >> 8, b + 1)
            kit.put("players", n * 2 & 255, b + 2); kit.put("players", n * 2 >> 8, b + 3); kit.put("players", h, b + 16)
        end
    end)
end
-- a walk of sticks: { { frames, stick }, ... }
function kit.walk(t) for _, s in ipairs(t) do kit.stick(s[2]); kit.wait(s[1]) end kit.stick(0) end
-- through the title and the menus to the course, with the keyboard
-- the numbers of F_* in game.h
kit.TITLE, kit.CONTROLS, kit.PLAYERS, kit.HIGH, kit.LEVEL, kit.BONUS, kit.NEXT = 1, 2, 3, 4, 5, 6, 7
function kit.on(screen, n)
    kit.till(function() return kit.get("front_what") == screen end, n or 2500, "screen " .. screen)
    kit.wait(20)
end
function kit.course(two, control)
    kit.till(function() return m.time:as_double() > 8 and kit.get("step_part") > 4 and kit.get("step_part") < 7 end, 2500, "the program starts")
    kit.on(kit.TITLE); kit.tap("M", 10)
    kit.on(kit.CONTROLS); kit.tap(control or "4", 10); kit.wait(20); kit.tap("C", 10)
    kit.on(kit.PLAYERS); if two then kit.tap("2", 10); kit.wait(20) end; kit.tap("C", 10)
    kit.on(kit.HIGH); kit.put("shown", 0); kit.put("shown", 0, 1); kit.tap("C", 10)
    kit.till(function() return kit.word("shown") > 0 and kit.word("shown") < 10 end, 2500, "the course")
end
local plan = coroutine.create(function() assert(loadfile(os.getenv("SKATE_PLAN")))(kit) end)
frame_done = emu.add_machine_frame_notifier(function()
    if coroutine.status(plan) == "dead" then return end
    local ok, e = coroutine.resume(plan)
    if not ok then print("harness: expect plan DIFFERENT " .. tostring(e)) end
    if coroutine.status(plan) == "dead" then print("harness: say END"); m:exit() end
end)
