-- The highlights of a match: a picture of the studio and of each scene, the score at the
-- end against the result, and the time of a scene.
kit.desk(77)
local L = kit.m
kit.setm(0x8905, 6); kit.setm(0x8903, 6); kit.setm(0x8907, 4); kit.setm(0x88C3, 0x8C)
kit.go(function() kit.click(0x7D, 0x1C) end, "please wait")
local t = kit.time()
kit.next_screen(3000, "the studio")
kit.say("the round takes %.2f seconds", kit.time() - t)
kit.snap("studio")
kit.wait(60); kit.snap("talk")
local n = 0
while kit.get("waits_fire") == 0 and n < 40 do
    kit.was = kit.shown()
    kit.till(function() return kit.shown() ~= kit.was or kit.get("waits_fire") == 1 end, 3000)
    if kit.get("waits_fire") == 1 then break end
    n = n + 1
    kit.wait(60)
    kit.snap("part" .. n)
end
kit.wait(20); kit.snap("results")
kit.say("%d parts, scenes %s", n, (L(0x88E0, 12):gsub(".", function(c) return string.format("%02x ", c:byte()) end)))
