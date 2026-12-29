--no-disk
-- Without the original the start-up says so, and nothing else comes.
kit.wait(700)
kit.snap("missing")
kit.check("no screen of the game", kit.shown() == 0)
