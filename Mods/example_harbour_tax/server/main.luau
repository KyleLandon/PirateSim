-- The Tide Office takes 10% of every sale.
local RATE = 0.10

-- A filter receives a value, may change it, and hands it back.
game.filter("sale", function(sale)
	local tax = math.floor(sale.price * RATE)
	sale.price -= tax
	game.save("collected", (game.load("collected") or 0) + tax)
	return sale
end)

-- Other mods can call this.
game.export("collected", function()
	return game.load("collected") or 0
end)
