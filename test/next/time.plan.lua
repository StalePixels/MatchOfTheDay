-- The time: at the desk and in a scene of the highlights every picture is a new one, and
-- the clock counts 50 steps a second. TIME_60 makes it a 60 Hz machine.
local io = kit.cpu.spaces["io"]
if TIME_60 then
    -- before the program looks at the speed
    kit.till(function() return kit.time() > 7.2 end, 4000)
    io:write_u8(0x243b, 0x05)
    io:write_u8(0x253b, io:read_u8(0x253b) | 4)
end
local steps, pictures, late, on = 0, 0, 0, false
count_tap = kit.memory:install_write_tap(kit.at.steps, kit.at.steps, "steps", function(a, v)
    if on then
        steps = steps + v; pictures = pictures + 1
        if v > 1 then late = late + 1 end
    end
end)
local function second(what)
    steps, pictures, late, on = 0, 0, 0, true
    local t = kit.time()
    kit.till(function() return kit.time() - t >= 2 end, 400)
    on = false
    local want = TIME_60 and 60 or 50
    kit.check(what, math.abs(steps / 2 - 50) <= 2 and math.abs(pictures / 2 - want) <= 2 and late == 0,
        string.format("%.1f steps and %.1f pictures a second, %d late", steps / 2, pictures / 2, late))
end
kit.desk(77)
kit.keys("P"); second("the pointer"); kit.keys()
kit.event(2)
second("the office")
kit.go(function() kit.click(0x60, 0xA2) end, "the desk")
kit.setm(0x8905, 6); kit.setm(0x8903, 6); kit.setm(0x8907, 4); kit.setm(0x88C3, 0x8C)
kit.go(function() kit.click(0x7D, 0x1C) end, "please wait")
kit.next_screen(3000, "the studio")
kit.was = kit.shown()
kit.till(function() return kit.shown() ~= kit.was end, 3000)
kit.wait(20)
second("a scene")
