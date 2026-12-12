-- an_anchor_of_the_timeshear (478771) -- SoD raid controller:
-- Lord Brekt (discord v54), the Seeds of Destruction capstone.
-- Registers the expedition loot event for the chest and adds the 72h
-- expedition lockout when the encounter signals completion.

local raid = require("sod_raids")

function event_spawn(e)
	e.self:SetEntityVariable("done", "0")
	local hard = raid.is_hard()
	e.self:SetEntityVariable("hard", hard and "1" or "0")
	local exp = eq.get_expedition()
	if exp.valid then
		exp:SetLootEventByNPCTypeID(raid.chest_for("BREKT", hard), raid.event_name("BREKT", hard))
	end
end

function event_signal(e)
	if e.signal == 1 and e.self:GetEntityVariable("done") ~= "1" then
		e.self:SetEntityVariable("done", "1")
		local exp = eq.get_expedition()
		local event_name = raid.event_name("BREKT", e.self:GetEntityVariable("hard") == "1")
		if exp.valid and not exp:HasLockout(event_name) then
			exp:AddLockout(event_name, eq.seconds("72h"))
		end
	end
end
