--no-disk
--network
-- Without the original on the card, the program downloads it, and the game starts. The first
-- man of the original's list is then in the state: a capital, and spaces after his name.
kit.till(function() return kit.time() > 12 and kit.shown() == 1 and kit.m(0x5FB4, 8):match("^%u%u+ *$") end, 13000,
    "the game after the download")
kit.check("downloaded", true, string.format("after %.0f seconds", kit.time()))
kit.snap("downloaded")
