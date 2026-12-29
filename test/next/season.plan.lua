-- From the first screen through a part of a season: weeks 1 to 11. season2 goes from
-- week 18 through the cup, and season3 through the end into the next season. Each week goes on at its
-- Saturday, and at its Wednesday when there is a cup match. What the plan writes, the
-- state at the start, each step, and the state after each match, goes to season.py.
local steps = {}
local function log(...) steps[#steps + 1] = string.format(...) end
local function state() return kit.m(0x5FB4, 0x2B07) end
local function poke(a, v) kit.setm(a, v); log("poke %d %d", a, v) end
local function keep(n) kit.write("state" .. n, state()); log("same %d", n) end

local first, last = SEASON_FIRST or 1, SEASON_LAST or 11
kit.desk(70)
poke(0x8915, 0)                                         -- no highlights
kit.setm(0x8906, first); kit.setm(0x8904, first); kit.setm(0x890A, first - 1)
kit.write("start", state())
local n, longest = 0, 0
local function slot(day, s)                             -- the slot, with what it brings
    poke(0x8905, day); poke(0x8903, day); poke(0x8907, s); poke(0x8904, kit.m(0x8906))
    local event = kit.m(0x88C0 + s - 1) & 0x7F
    -- the time at the desk changes the random number: the first write of it after the press
    local seen = {}
    local tap = kit.memory:install_write_tap(0x38ef, 0x38f0, "seed", function(a, v) if not seen[a] then seen[a] = v end end)
    kit.was = kit.shown()
    kit.click(0x7D, 0x1C)
    local t = kit.time()
    kit.till(function() return seen[0x38ef] and seen[0x38f0] end, 60, "the random number")
    tap:remove()
    log("poke %d %d", 0x88EF, seen[0x38ef]); log("poke %d %d", 0x88F0, seen[0x38f0])
    log("slot")
    if event ~= 0 or s == 5 then
        -- fire on each screen until the desk is back. An empty slot brings no screen
        kit.till(function()
            if event == 0 and kit.get("at_desk") == 1 and kit.shown() == kit.was and kit.m(0x8907) ~= s then return true end
            if kit.get("at_desk") == 1 and kit.shown() ~= kit.was then return true end
            if kit.get("waits_fire") == 1 then
                if longest < kit.time() - t then longest = kit.time() - t end
                kit.fire()
            end
            return kit.time() - t > 60
        end, 6000, "the desk again")
    end
    kit.wait(12)
    n = n + 1
    keep(n)
end
while kit.m(0x8906) <= last do
    local w = kit.m(0x8906)
    -- this Saturday: the fixed match, then the last slot, which is the end of the week
    poke(0x88C0 + 3, 0x8C)
    slot(6, 4)
    if kit.get("restart") == 1 or kit.m(0x8906) < w then break end
    poke(0x88C0 + 4, 0)
    slot(6, 5)
    if kit.m(0x8906) == 1 then break end
    if w >= 20 and w < 30 and w % 2 == 0 and kit.m(0x88F2) < 7 then
        poke(0x88C0 + 4, 0x8C)
        slot(3, 5)
    end
    if n % 12 == 0 then kit.say("week %d", kit.m(0x8906)) end
end
kit.write("steps", table.concat(steps, "\n"))
kit.say("%d steps, the longest wait is %.2f seconds", n, longest)
