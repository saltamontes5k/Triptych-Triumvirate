-- CHRMSerpentSeeker: Serpent Seeker's Charm of Lore (53505, and its Enchanted
-- 1053505 and Legendary 2053505 upgrades, which share this charm file).
--
-- Librarian Hemfar promises the charm grows in power as you bring him the
-- artifacts of the Serpent's Spine, so its stats scale with the distinct
-- artifacts in the character's ledger (the charm_of_lore_artifacts bucket that
-- crescent/#Librarian_Hemfar.pl keeps, the same count the Cartographer title
-- uses), out of 37. A count kept in the older charm_of_lore_count quest global
-- is a floor, as in Hemfar's script. Fork fix F05/F131 (second pass): with no
-- script the charm sat at full power from the first moment (F131's fallback).

local TOTAL = 37
local ARTIFACT = {}
for id = 58715, 58750 do ARTIFACT[id] = true end
ARTIFACT[58767] = true

function event_scale_calc(e)
	local seen, count = {}, 0
	for id in string.gmatch(e.owner:GetBucket("charm_of_lore_artifacts"), "%d+") do
		id = tonumber(id)
		if ARTIFACT[id] and not seen[id] then
			seen[id] = true
			count = count + 1
		end
	end
	local legacy = tonumber(eq.get_qglobals(e.owner)["charm_of_lore_count"]) or 0
	if legacy > count then count = legacy end
	if count > TOTAL then count = TOTAL end
	e.self:SetScale(count / TOTAL)
end
