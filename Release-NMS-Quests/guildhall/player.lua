function event_connect(e)
	-- Ensure we catch all methods of entering zone
	event_enter_zone(e);
end

function event_enter_zone(e)
	-- Basic halls still require a guild. A permanent housing hall may admit
	-- named visitors; the loaded C++ housing bootstrap proves that context.
	if e.self:IsInAGuild() == false then
		if eq.get_zone_instance_version() == 0 and eq.get_zone_instance_id() > 0 then
			eq.set_timer("housing_visitor_entry", 1000);
		else
			e.self:MovePC(344, 19, -55, 5, 0); -- Guild Lobby
			return;
		end
	end

	-- Only the uninstanced basic hall delegates to legacy guild instancing.
	-- An explicitly allocated housing hall can also use version 0.
	if eq.get_zone_instance_version() == 0 and eq.get_zone_instance_id() == 0 then
		e.self:SendToGuildHall();
	end

	eq.set_timer("zone_in", 3 * 1000);
end

local portals = {
	[10092] = {"The Plane of Hate",186,-393,656,3},
	[10094] = {"The Plane of Sky",71,539,1384,-664},
	[64191] = {"Dragonscale Hills",442,-1954,3916,19},
	[76000] = {"The Northern Plains of Karana",13,1209,-3685,-5},
	[76001] = {"East Commonlands",22,-140,-1520,3},
	[76002] = {"The Lavastorm Mountains",27,460,460,-86},
	[76003] = {"Toxxulia Forest",38,-916,-1510,-33},
	[76004] = {"The Greater Faydark",54,-441,-2023,4},
	[76005] = {"The Dreadlands",86,9658,3047,1052},
	[76006] = {"The Iceclad Ocean",110,385,5321,-17},
	[76007] = {"Cobalt Scar",117,-1634,-1065,299},
	[76009] = {"The Twilight Sea",170,-1028,1338,39},
	[76010] = {"Stonebrunt Mountains",100,673,-4531,0},
	[76011] = {"Wall of Slaughter",300,-943,13,130},
	[76012] = {"Barindu, Hanging Gardens",283,209,-515,-119},
	[76070] = {"The Undershore",362,-750,-1002,48},
	[88735] = {"Arcstone, Isle of Spirits",369,1630,-279,5},
	[88736] = {"Goru`kar Mesa",397,-85,-2050,19},
	[88737] = {"your guild banner",1,1,1,1}, -- Not Implemented
	[88738] = {"Katta Castrum",416,-2,-425,-19},
	[88739] = {"The Plane of Time",219,0,110,8},
	[88740] = {"Brell`s Rest",480,-23,-619,36},
	-- Replacement crystal ids the merchant has stocked for the same destinations
	-- (plus five destinations the original 21-stone table never listed).
	[876000] = {"The Northern Plains of Karana",13,1209,-3685,-5},
	[876001] = {"East Commonlands",22,-140,-1520,3},
	[876003] = {"Toxxulia Forest",38,-916,-1510,-33},
	[876004] = {"The Greater Faydark",54,-441,-2023,4},
	[876005] = {"The Dreadlands",86,9658,3047,1052},
	[876006] = {"The Iceclad Ocean",110,385,5321,-17},
	[976010] = {"Everfrost Peaks",30,629,3139,-60},
	[976013] = {"The Scarlet Desert",175,-1678,-1054,-98},
	[976014] = {"The Western Wastes",120,-3499,-4099,-18},
	[976015] = {"The Field of Bone",78,1617,-1684,-50},
	[976016] = {"Barindu, Hanging Gardens",283,590,-1457,-123}
};

function event_timer(e)
	eq.stop_timer(e.timer);
	if e.timer == "housing_visitor_entry" then
		if e.self:GetEntityVariable("housing_verified_interior") ~= tostring(eq.get_zone_instance_id()) then
			e.self:MovePC(344, 19, -55, 5, 0);
		end
		return;
	end
	local guild_portal = ("guild_portal-"..e.self:GuildID());
	local portal_zone_item = tonumber(eq.get_data(guild_portal)) or 0;

	if portal_zone_item > 0 and portals[portal_zone_item] ~= nil then
		e.self:Message(MT.Tell, "Zeflmin Welikanin says, The teleport stone is currently aligned to ".. portals[portal_zone_item][1]);
	end
end

function event_popup_response(e)
	if portals[e.popup_id] ~= nil then
		e.self:MovePC(portals[e.popup_id][2], portals[e.popup_id][3], portals[e.popup_id][4], portals[e.popup_id][5],0);
	end
end
