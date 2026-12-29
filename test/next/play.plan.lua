-- What a player does by hand, checked in the state: icons and the diary, positions, for
-- sale, sessions, a purchase, a sale, and the four controls.
kit.desk(70)
local m, set = kit.m, kit.setm
local function word(a) return m(a) + 256 * m(a + 1) end
local function club(t) return 0x8424 + 55 * (m(0x7ED4 + 17 * (t - 1) + 16) - 1) end
local function men(t) local n = 0; while n < 20 and word(club(t) + 2 * n) ~= 0 do n = n + 1 end return n end
local function man(t, i) return 0x5FB4 + 24 * (word(club(t) + 2 * (i - 1)) - 1) end
local function money(t) return word(club(t) + 46) + 65536 * m(club(t) + 48) end
local function back(x, y) kit.go(function() kit.click(x, y) end) end

local weights = kit.m(0x51E8, 4)
kit.check("the scout's weights come from the disk", weights:byte(4) == 1 and weights:byte(2) > weights:byte(1))

-- the diary
local function put(ix, iy, slot)
    kit.click(ix, iy); kit.wait(4)
    kit.to(32, 40 * slot - 36); kit.fire(); kit.wait(6)
end
put(0x98, 0x08, 2)
kit.check("an icon in slot 2", m(0x88C1) == 1)
put(0xE8, 0x30, 4)
kit.check("another in slot 4", m(0x88C3) == 6)
kit.click(0x24, 0x28); kit.wait(6)
kit.check("slot 2 is free again", m(0x88C1) == 0)
kit.click(0x7D, 0x8C); kit.wait(6)
kit.check("the next day", m(0x8902) == 2 and m(0x8903) == 2)
kit.click(0x7D, 0xAC); kit.wait(6)
kit.check("and back", m(0x8902) == 1 and m(0x8903) == 1)
kit.click(0xC0, 0x80); kit.wait(6)
kit.check("highlights off", m(0x8915) == 0)

-- the team
kit.event(1)
local p = man(70, 3)
local was = m(p + 12)
kit.click(0xC0, 0x90)                               -- beside the names: the next pointer
kit.check("the pointer is GK", kit.get("point_shape") == 1)
kit.click(0x34, 0x18 + 8)
kit.check("a man leaves the team", was ~= 0 and m(p + 12) == 0)
kit.fire(); kit.wait(4)
kit.check("one keeper is enough", m(p + 12) == 0)
for _ = 1, 5 do kit.click(0xC0, 0x90) end
kit.check("the pointer is FT", kit.get("point_shape") == 6)
kit.click(0x34, 0x20)
kit.check("he is for sale", m(0x893E + 2) == 1)
kit.to(0, 0); kit.keys("OQ"); kit.wait(8); kit.keys(); kit.wait(3); kit.fire(); kit.wait(10)
local n = 0
for i = 1, men(70) do if m(man(70, i) + 12) ~= 0 then n = n + 1 end end
-- a place stays empty when no fit man has a skill for it
kit.check("the corner chooses a team", n >= 11 and n <= 13, tostring(n))
back(0xD8, 0xB0)

-- the physio
set(0x8905, 2); set(0x8903, 2); set(0x8907, 1)
kit.event(2); back(0x60, 0x90)
kit.click(0x70, 0x18)
kit.check("a session", m(0x8916 + 2) == 3, tostring(m(0x8916 + 2)))
kit.fire(); kit.wait(4)
kit.check("and none", m(0x8916 + 2) == 0)
back(0xD8, 0xB0); back(0x60, 0xA2)

-- a purchase
set(0x8905, 3); set(0x8903, 3); set(0x8907, 1); set(0x890E, 3)
set(0x898E, 65); set(0x898F, 4); set(0x8990, 66); set(0x8991, 5)
local a, b, c, who = men(70), men(65), money(70), man(65, 4)
kit.event(3); back(0x60, 0x20); back(0x64, 0x08); back(0x18, 0x86)
kit.check("he comes", men(70) == a + 1 and men(65) == b - 1 and man(70, a + 1) == who)
kit.check("for ten weeks of his wage", c - money(70) == 10 * word(who + 21), string.format("%d", c - money(70)))
kit.check("the list moves up", m(0x898E) == 66 and m(0x8990) == 0)
back(0xD8, 0xB0); back(0x60, 0x70)

-- a sale
set(0x8905, 4); set(0x8903, 4); set(0x8907, 1)
set(0x89D1, 1); set(0x89CD, 2); set(0x89CF, 75)
a, c, who = men(70), money(70), man(70, 2)
kit.event(3); back(0x60, 0x18); back(0x18, 0x8A)
kit.check("he goes", men(70) == a - 1 and man(70, 2) ~= who)
kit.check("the money comes", money(70) - c == 10 * word(who + 21), string.format("%d", money(70) - c))

-- the four controls: left, right, up, down
local stick = 0
stick_tap = kit.cpu.spaces["io"]:install_read_tap(0x001f, 0xff1f, "stick", function(at, v) if at & 0xff == 0x1f then return stick end end)
for n, k in ipairs { "OPQA", "6798", 0, "5876" } do
    kit.put("controls", n)
    kit.put("point_x", 100); kit.put("point_y", 100); kit.wait(3)
    local good = true
    for i = 1, 4 do
        local x, y = kit.get("point_x"), kit.get("point_y")
        if n == 3 then stick = ({ 2, 1, 8, 4 })[i] else kit.keys(k:sub(i, i)) end
        kit.wait(6); kit.keys(); stick = 0; kit.wait(2)
        local dx, dy = kit.get("point_x") - x, kit.get("point_y") - y
        good = good and ({ dx < 0 and dy == 0, dx > 0 and dy == 0, dy < 0 and dx == 0, dy > 0 and dx == 0 })[i]
    end
    kit.check("control " .. n, good)
end
