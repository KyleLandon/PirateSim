-- In fog, every night catch also brings up glass eels.
game.on("fish_caught", function(catch)
	if catch.weather == "fog" and catch.night then
		game.give(catch.player, "example_night_eels:glass_eel", 2)
	end
end)

game.on("day_ended", function()
	game.log("The Tide Office has taken " .. game.call("example_harbour_tax", "collected") .. " silver so far")
end)
