-- A picture of each screen that does not come in a first week. The plan writes the state
-- that brings it.
kit.desk(70)
local set = kit.setm
local function back(x, y) kit.go(function() kit.click(x, y) end) end
local function pairs_to(a, n) for i = 0, n - 1 do set(a + 2 * i, 61 + i); set(a + 2 * i + 1, 1 + i % 16) end end
local function now(day, s) set(0x8905, day); set(0x8903, day); set(0x8907, s) end

kit.event(4); kit.wait(30); kit.snap("trainer")
back(0x60, 0x86); kit.click(0xA8, 0x20); kit.wait(5); kit.snap("training")
kit.tap("O", 40); kit.fire(); kit.click(0xA8, 0x30); kit.wait(5); kit.snap("training2")
back(0xD8, 0xB0); back(0x60, 0x9A)

now(1, 1)
kit.event(5); kit.snap("scout")
kit.click(0x60, 0x9A); kit.wait(40); kit.snap("scout_position")
kit.click(0x60, 0x9A); kit.wait(40); kit.snap("scout_yes"); kit.go(kit.fire)
now(2, 1); set(0x89C4, 1); set(0x890E, 1)
kit.event(5); back(0x60, 0xA6); kit.snap("report"); kit.go(kit.fire); back(0x60, 0xAE)
now(3, 1); set(0x89C4, 0); set(0x890E, 3); pairs_to(0x898E, 9)
kit.event(5); back(0x60, 0xA6); kit.snap("signings"); kit.go(kit.fire); back(0x60, 0xAE)

now(4, 1)
kit.event(3); back(0x60, 0x20); kit.snap("purchase")
back(0x64, 0x18); kit.snap("purchase_man")
kit.click(0x18, 0x70); kit.wait(10); kit.snap("purchase_next")
back(0x18, 0x8A); back(0xD8, 0xB0); back(0x60, 0x70)

now(1, 1); set(0x89D1, 1); set(0x89CD, 3); set(0x89CF, 75)
kit.event(3); kit.snap("sale"); back(0x60, 0x18); kit.snap("sale_man"); back(0x18, 0x8A)
now(2, 1); set(0x89D1, 2); set(0x89D2, 66)
kit.event(3); kit.snap("job"); back(0x70, 0x6E)

now(3, 1); set(0x89D0, 3); set(0x89CD, 40); set(0x89CE, 0); set(0x89CF, 71)
kit.event(13); kit.wait(60); kit.snap("news"); kit.go(kit.fire)

now(4, 2); set(0x8906, 17); set(0x8904, 17)
kit.event(2); kit.wait(30); kit.snap("snow"); back(0x60, 0xA2)

now(3, 5); set(0x8906, 20); set(0x8904, 20); set(0x8915, 0); set(0x88F2, 1)
for i = 0, 63 do set(0x8A56 + i, i + 1) end
set(0x8A56 + 63, 70)
kit.event(12); kit.snap("cup"); kit.go(kit.fire, "the second page"); kit.snap("cup2"); kit.go(kit.fire)

-- the moves of the week
now(5, 1); set(0x8A9A, 5)
for i = 0, 4 do for k, v in ipairs { 20 + i * 9, 0, 61 + i, 80 - i, i % 2 } do set(0x8A9B + 5 * i + k - 1, v) end end
kit.event(6); kit.go(kit.fire); kit.snap("moves"); kit.go(kit.fire)

now(6, 5); set(0x8906, 38); set(0x8904, 38); set(0x88C4, 0)
kit.go(function() kit.click(0x7D, 0x1C) end); kit.snap("season")
kit.go(kit.fire); kit.next_screen(3000); kit.snap("desk2")

set(0x89D0, 1)
kit.event(13); kit.wait(60); kit.snap("sacked")
kit.go(kit.fire); kit.snap("again")
