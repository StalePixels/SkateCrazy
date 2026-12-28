-- Pictures of the way from the title to the course.
local k = ...
k.on(k.TITLE, 4000); k.wait(130); k.snap("title"); k.tap("M", 10); k.on(k.CONTROLS); k.wait(40); k.snap("controls"); k.tap("C", 10)
k.on(k.PLAYERS); k.wait(40); k.snap("players"); k.tap("C", 10); k.on(k.HIGH); k.snap("high"); k.tap("C", 10)
k.on(k.LEVEL); k.wait(40); k.snap("level"); k.till(function() return k.word("shown") > 0 end, 1500, "the course"); k.snap("life")
