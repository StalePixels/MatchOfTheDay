-- Save, change, load: the state is the saved one. A damaged file leaves the game as it is.
kit.desk(65)
local function state() return kit.m(0x5FB4, 0x2B07) end
local function menu(x)
    kit.go(function() kit.click(0x98, 0x80) end, "the save menu")
    kit.go(function() kit.click(x, 0x5C) end, "what comes after it")
end
local a = state()
menu(0x98)
kit.check("back at the desk", kit.get("at_desk") == 1)
kit.check("save changes nothing", state() == a)
for i = 0, 60 do kit.setm(0x8500 + i, 0x55) end
kit.setm(0x890D, 4)
local b = state()
kit.check("the state is another", b ~= a)
menu(0x38)
kit.check("load gives it back", state() == a)
kit.snap("after")
-- the sum does not agree: one byte of what comes from the card is changed
local hit = 0
damage_tap = kit.memory:install_write_tap(0x6000, 0x7fff, "damage", function(at, v)
    if kit.get("quiet") == 1 and hit == 0 and at > 0x7000 then hit = 1; return v ~ 1 end
end)
kit.setm(0x890D, 5)
local c = state()
menu(0x38)
damage_tap:remove()
kit.snap("damaged")
kit.check("a damaged file is refused", state() == c and kit.get("waits_fire") == 1)
