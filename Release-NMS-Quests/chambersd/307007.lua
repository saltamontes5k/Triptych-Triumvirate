-- Master_of_Specialization - Muramite Proving Grounds chamber Master (PoR gate + trial AA)
-- NMS progression: all six chamber Masters must fall before Prophecy of Ro unlocks, and each
-- clear records the trial for each eligible client and advances Trials of Mata Muram (AA 466).
-- Memory NPC is global/26000.pl; hailing it grants the PoR subflag.

local memory = require("nms_memory")

function event_death_complete(e)
	-- PoR gate subflag
	memory.spawn(e, "PoR", "master of specialization")

	-- Trials of Mata Muram (AA 466): one rank per distinct trial; ranks 1-5 give +8
-- to all resist caps, rank 6 brings the total to +50. A per-character data flag
-- stops a repeated clear of the same trial from advancing the line again.
local aa_id = 466
local trial_key = "mpg_trial_specialization"
local list = eq.get_entity_list():GetClientList()
for c in list.entries do
	if c.valid and not c:GetGM() and c:GetLevel() >= 65 then
		local key = trial_key .. c:CharacterID()
		if eq.get_data(key) ~= "1" then
			local owned = c:GetAAByAAID(aa_id)
			if owned < 6 then
				if c:GrantAlternateAdvancementAbility(aa_id, owned + 1) then
					eq.set_data(key, "1")
					c:Message(MT.Yellow, "Your trial is recorded. Trials of Mata Muram is now rank " .. (owned + 1) .. " of 6.")
				end
			else
				eq.set_data(key, "1")
			end
		end
	end
end
end
