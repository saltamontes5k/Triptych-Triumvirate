task_ids = require('task_ids')

function event_enter_zone(e)
	if not e.self:IsTaskActive(task_ids.oow_rss) and not e.self:IsTaskCompleted(task_ids.oow_rss) then
		e.self:AssignTask(task_ids.oow_rss)
	end
	local qglobals = eq.get_qglobals(e.self);	
	if(qglobals["ranger_epic"] == "8" and qglobals["rng_spawn_rss"] == nil and not eq.get_entity_list():IsMobSpawnedByNpcTypeID(334087)) then
		eq.load_encounter("ranger_2_0");
		eq.unique_spawn(334087,0,0,2.8,1382,60.5,320); --#Craftmaster_Tieranu (334087)	
		eq.set_global("rng_spawn_rss","1",0,"H2"); -- epic guide fix 2026-11-16: per character (was option 2, zone-wide: one ranger locked out every other)
	end	
end


function event_loot(e)
	if(true and e.item:GetID() == 11427) then
		local qglobals = eq.get_qglobals(e.self);
		if(qglobals["ranger_epic"] == "8") then
			if(qglobals["rng_rss_chest"] == nil ) then
				eq.spawn2(893,0,0,e.self:GetX(),e.self:GetY(),e.self:GetZ(),e.self:GetHeading()); -- #a chest (Epic 2.0)
				eq.set_global("rng_rss_chest","1",5,"F");
			end
		else
			return 1;
		end		
	end
end
