-- The scenes for the screenshots in docs/screenshots.
kit.desk(72)
local set = kit.setm
-- a week in work
set(0x8905, 4); set(0x8903, 4); set(0x8907, 1); set(0x8906, 6); set(0x8904, 6)
for i, e in ipairs { 2, 4, 1, 5, 3 } do set(0x88C0 + i - 1, e) end
kit.go(function() kit.click(0xC0, 0xA0) kit.click(0xE8, 0x80) end); kit.go(kit.fire)
kit.to(0x58, 0x8C); kit.snap("desk")
-- the physio
kit.event(2); kit.to(0xE0, 0xA8); kit.wait(30); kit.snap("office")
kit.go(function() kit.click(0x60, 0xA2) end)
-- the highlights: many moments, to choose from
set(0x8905, 6); set(0x8903, 6); set(0x8907, 4); set(0x88C3, 0x8C)
kit.go(function() kit.click(0x7D, 0x1C) end)
kit.next_screen(3000, "the studio")
local n = 0
while kit.get("waits_fire") == 0 and n < 60 do
    kit.wait(45); n = n + 1; kit.snap(string.format("m%02d", n))
end
