-- Runs in the Next, as a probe of pinesy-harness. It runs a plan: a Lua file that
-- presses keys and reads the program's variables, by the names in the link map.
--   MATCH_MAP   the link map of the NEX
--   MATCH_PLAN  the plan
--   MATCH_OUT   a folder for what the plan writes
-- A plan runs as a coroutine. What it can call is in `kit`.
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local screen = m.screens[":screen"] or select(2, next(m.screens))
local ram = emu.item(m.devices[":ram"].items["0/m_pointer"])
local at = {}
for l in io.lines(os.getenv("MATCH_MAP")) do
    local n, a = l:match("^_(%w[%w_]*)%s+= %$(%x+)")
    if n then at[n] = tonumber(a, 16) end
end
local held = {}
local rows = { "cZXCV", "ASDFG", "QWERT", "12345", "09876", "POIUY", "eLKJH", "sSMNB" }
port_tap = ports:install_read_tap(0x00fe, 0xfffe, "keys", function(a, v)
    if a & 0xff ~= 0xfe then return end
    local bits = 0
    for i = 0, 7 do
        if (a >> 8) & (1 << i) == 0 then bits = bits | (held[i] or 0) end
    end
    return (v | 0x1f) & ~bits
end)
kit = {}
function kit.keys(s)
    held = {}
    for c in (s or ""):gmatch(".") do
        for i, r in ipairs(rows) do
            local p = r:find(c, 1, true)
            if p then held[i - 1] = (held[i - 1] or 0) | (1 << (p - 1)) end
        end
    end
end
-- variables of main memory
function kit.get(n, o) return mem:read_u8(assert(at[n], n) + (o or 0)) end
function kit.put(n, v, o) mem:write_u8(assert(at[n], n) + (o or 0), v) end
function kit.page(p, len, o) return pinesy.ram_read(0x40000 + p * 0x2000 + (o or 0), len) end
-- the state, by the address of the original: 0x5000 is the start of page 24
function kit.m(a, n)
    local s = kit.page(24, n or 1, a - 0x5000)
    return n and s or s:byte()
end
function kit.setm(a, v) ram:write(0x40000 + 24 * 0x2000 + a - 0x5000, v) end
function kit.wait(n) for _ = 1, n or 1 do coroutine.yield() end end
function kit.till(f, n, what)
    for _ = 1, n or 3000 do if f() then return true end coroutine.yield() end
    print("harness: expect " .. (what or "a condition") .. " DIFFERENT never")
    kit.snap("stuck")
    error("stop")
end
function kit.tap(s, a, b) kit.keys(s); kit.wait(a or 6); kit.keys(); kit.wait(b or 6) end
function kit.snap(name) screen:snapshot(os.getenv("MATCH_OUT") .. "/" .. name .. ".png") end
function kit.write(name, s)
    local f = assert(io.open(os.getenv("MATCH_OUT") .. "/" .. name, "wb"))
    f:write(s); f:close()
end
function kit.say(...) print("harness: say " .. string.format(...)) end
function kit.check(what, ok, more) print("harness: expect " .. what .. (more and " " .. more or "") .. (ok and " MATCH" or " DIFFERENT")) end
kit.time = function() return m.time:as_double() end
kit.memory, kit.at, kit.pinesy, kit.cpu = mem, at, pinesy, cpu
-- the screens count themselves
function kit.shown() return kit.get("screens_shown") end
function kit.next_screen(n, what)
    local was = kit.was or 0
    kit.till(function() return kit.shown() ~= was end, n or 1500, what or "a new screen")
    kit.was = kit.shown()
    kit.wait(12)
end
-- a press that brings a screen
function kit.go(f, what) kit.was = kit.shown(); f(); kit.next_screen(nil, what) end
function kit.fire() kit.tap("M", 5, 5) end
-- the pointer to a place, with the keys
function kit.to(x, y)
    for _ = 1, 700 do
        local px, py, k = kit.get("point_x"), kit.get("point_y"), ""
        if math.abs(px - x) > 3 then k = k .. (px < x and "P" or "O") end
        if math.abs(py - y) > 3 then k = k .. (py < y and "A" or "Q") end
        if k == "" then break end
        kit.keys(k); kit.wait(1)
    end
    kit.keys(); kit.wait(3)
end
function kit.click(x, y) kit.to(x, y); kit.fire() end
-- from power on to the desk, with a team
function kit.desk(team)
    kit.till(function() return kit.time() > 8 and kit.shown() ~= 0 end, 4000, "the first screen")
    kit.was = kit.shown(); kit.wait(12)
    kit.go(function() kit.tap("1") end, "please wait")
    kit.next_screen(3000, "the choice of a team")
    if team then kit.setm(0x8908, team) end
    kit.go(function() kit.click(0x60, 0x74) end, "the desk")
end
-- an event now, and what it brings
function kit.event(n) kit.setm(0x88C0 + kit.m(0x8907) - 1, n); kit.go(function() kit.click(0x7D, 0x1C) end, "event " .. n) end

local run = coroutine.create(function()
    kit.wait(200)
    dofile(os.getenv("MATCH_PLAN"))
    print("harness: say END")
    m:exit()
end)
frame_tap = emu.add_machine_frame_notifier(function()
    if coroutine.status(run) == "dead" then return end
    local ok, e = coroutine.resume(run)
    if not ok then
        print("harness: say error " .. tostring(e))
        print("harness: expect the plan DIFFERENT stopped")
        m:exit()
    end
end)
