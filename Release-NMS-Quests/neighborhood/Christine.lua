--[[
	Christine (npc 712000) - Sunrise Hills (neighborhood, zone 712)

	The neighbourhood realtor. One free home per ACCOUNT: a free personal plot in
	Sunrise Hills plus a starter house item to place on it. The housing system's own
	estate row is the claim ledger (request_key "christine:newbie:<account>"), so an
	alt on the same account cannot claim a second free home.

	The old NMS housing tables are retired archives; this uses the upstream housing
	model only. A claim grants the plot through eq.housing_newbie_claim and hands over
	the house item. Placing the item is the normal upstream house-binding flow.
]]

local STARTER_HOUSE_ITEM = 61895 -- Cobbler Style Plaster House, Stucco interior
local STARTER_HOUSE_NAME = "Cobbler Style Plaster House, Stucco interior"
local POK_RETURN = { zone = 202, x = 1398.0, y = -306.0, z = -124.0, h = 328.0 }
local HOUSE_KEY_ITEM = 9015300 -- Sunrise Hills House Key (global/items/9015300.lua)
local HOUSE_KEY_NAME = "Sunrise Hills House Key"

function event_say(e)
	local c = e.other
	if not c or not c:IsClient() then return end

	local name    = c:GetCleanName()
	local account = c:AccountID()

	if e.message:findi("hail") then
		if eq.housing_newbie_claimed(account) ~= 0 then
			e.self:Say("Ah, " .. name .. ", welcome back! Your account has already claimed its free " ..
				"home in Sunrise Hills. If you have built your house, the Real Estate window on your " ..
				"plot will let you manage it. I can also [" ..
				eq.say_link("return you to the Plane of Knowledge") .. "] when you are finished here, or give you a [" ..
				eq.say_link("key") .. "] to your house if you ever need another way in.")
		else
			e.self:Say("Welcome to Sunrise Hills, " .. name .. "! I look after the neighbourhood's " ..
				"new arrivals. Every account is entitled to one free plot, the lot it stands on, and " ..
				"a starter house to put on it. Say the word [" .. eq.say_link("claim") .. "] and I " ..
				"shall draw up the papers. I can also [" ..
				eq.say_link("return you to the Plane of Knowledge") .. "] when you are finished here.")
		end
		return
	end

	if e.message:findi("claim") then
		if eq.housing_newbie_claimed(account) ~= 0 then
			e.self:Say("Your account has already claimed its one free home, " .. name .. ". " ..
				"Only one free home is granted per account - alts cannot claim another.")
			return
		end

		local plot = eq.housing_newbie_claim(c:CharacterID(), account)
		if plot == 0 then
			e.self:Say("I am sorry, " .. name .. ", the ledger shows this account already owns a " ..
				"home in Sunrise Hills, or there is no vacant plot left to grant.")
			return
		end

		local address = eq.housing_plot_label(plot)
		c:SummonItem(STARTER_HOUSE_ITEM, 1)
		e.self:Say("Congratulations, " .. name .. "! Lot " .. address .. " is yours, " ..
			"and it is recorded in your name. I have also given you a " .. STARTER_HOUSE_NAME ..
			" - check your bags, stand on your plot, and Place the house to build your home. " ..
			"Welcome to the neighbourhood!")
		return
	end

	if e.message:findi("key") then
		local home = eq.housing_home(c:CharacterID())
		if not home or (home.instance_id or 0) == 0 then
			e.self:Say("I have no key to give you yet, " .. name .. ". You have no house standing on a " ..
				"Sunrise Hills plot right now - place a house on your plot first, then ask me for a [" ..
				eq.say_link("key") .. "].")
			return
		end
		local where = (home.address and home.address ~= "") and (" to " .. home.address) or ""
		if c:CountItem(HOUSE_KEY_ITEM) > 0 then
			e.self:Say("You already carry a " .. HOUSE_KEY_NAME .. ", " .. name .. ". Click it and it will " ..
				"carry you straight" .. where .. ".")
			return
		end
		c:SummonItem(HOUSE_KEY_ITEM, 1)
		e.self:Say("Here is a " .. HOUSE_KEY_NAME .. ", " .. name .. " - a key" .. where .. ". " ..
			"Click it whenever you need another way in; it carries you straight into your house's interior.")
		return
	end

	if e.message:findi("return") or e.message:findi("plane of knowledge") then
		e.self:Say("Safe travels, " .. name .. ".")
		c:MovePC(POK_RETURN.zone, POK_RETURN.x, POK_RETURN.y, POK_RETURN.z, POK_RETURN.h)
		return
	end
end

function event_trade(e)
	local item_lib = require("items")
	item_lib.return_items(e.self, e.other, e.trade)
end
