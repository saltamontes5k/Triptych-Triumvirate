-- global/items/script_8838.lua -- Clockwork Key (36445, "a key with movable
-- teeth"). Right-click slides the currently adjusted tooth; waiting six
-- seconds between slides advances to the next tooth. When all eight
-- teeth match, click the Mansion door in Fortress Mechanotus.
--
-- Fork fix F26 (second pass): item 36445 has scriptfileid 8838, so the server
-- loads script_8838 for it. This file was named 8838.lua, which is the script
-- of item 8838 (Rough Darkwood Compound Bow), so the key did nothing and the
-- bow slid the key's teeth. Only the key itself may slide them.
local prog = require("sof_progression")

function event_item_click(e)
	if e.owner == nil or e.self == nil or e.self:GetID() ~= prog.ITEM.key_configurable then
		return
	end
	prog.lock_slide(e.owner)
end
