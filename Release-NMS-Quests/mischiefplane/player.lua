function event_loot(e)
	if(e.item:GetID() == 54293) then
		local qglobals = eq.get_qglobals(e.self);
		if(qglobals["ench_epic"] ~= nil and qglobals["ench_epic"] >= "3" and qglobals["ench_epic_pom"] == nil  ) then
			eq.spawn2(283157,0,0,e.self:GetX(),e.self:GetY(),e.self:GetZ(),e.self:GetHeading()); -- #a chest (Epic 1.5)
			eq.set_global("ench_epic_pom","1",5,"F");
		end
	end
end
-- An Epic Request (OoW): rogue trial skill hook, logic in lua_modules/epic_request.lua
function event_use_skill(e)
	local ER = require("epic_request")
	ER.rogue_skill(e)
end