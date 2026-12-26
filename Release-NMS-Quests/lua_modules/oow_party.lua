-- oow_party: party-size helper for Omens of War encounter scripts (Ascendant, 2026-11).
--
-- Policy: OoW content must be completable by 1-2 players with mercs/pets. Scripts call
-- party.small() to soften timers / add counts / escalations for small parties and leave the
-- full event untouched for groups and raids. Mercenaries and pets are never counted as players
-- (a pet or merc on a hate list counts as its owner).
--
--   local party = require("oow_party");
--   if party.small() then ... end            -- zone/instance count (no npc)
--   if party.small(e.self) then ... end      -- count for the fight against this npc
--   local ids = party.hate_ids(e.self);      -- entity ids of clients + pets + mercs on the hate list
--   party.unstun_ids(ids);                   -- UnStun each id that is still valid
--
-- Counting rules for party.size(npc):
--   * inside an instance (MPG trials, Anguish, Dranik instances, Tyrael DZs): the instance
--     roster from eq.get_characters_in_instance(), the same list the trial scripts snapshot
--     as player_list at spawn time (npc is ignored);
--   * public zone with an npc: distinct non-GM clients on the npc's hate list (pets and mercs
--     count as their owner) plus those clients' group and raid members that are in the zone;
--     an empty hate list is seeded from the non-GM clients within 400 units of the npc;
--   * no npc (or an invalid one): non-GM clients currently in the zone;
--   * if the result is 0 for any reason the zone client count is used as a fallback.
-- Everything is nil-safe: a bad object never throws, it just counts as nothing.
local party = {};

party.SMALL_PARTY_MAX = 2;
party.SEED_RADIUS = 400;

local function ok_obj(o)
	return o ~= nil and o.valid == true;
end

-- Number of non-GM clients in the current zone.
local function clients_in_zone()
	local count = 0;
	local client_list = eq.get_entity_list():GetClientList();
	for client in client_list.entries do
		if client.valid and client:Admin() < 80 then
			count = count + 1;
		end
	end
	return count;
end

-- Client that owns / is this mob: the client itself, a pet's owner, a merc's owner. nil otherwise.
local function owning_client(mob)
	if not ok_obj(mob) then return nil; end
	local ok, res = pcall(function()
		if mob:IsClient() then
			return mob:CastToClient();
		end
		local owner = nil;
		if mob:IsMerc() then
			owner = mob:CastToMerc():GetOwner();
		elseif mob:IsPet() then
			owner = mob:GetOwner();
		end
		if ok_obj(owner) and owner:IsClient() then
			return owner:CastToClient();
		end
		return nil;
	end);
	if ok and ok_obj(res) then return res; end
	return nil;
end

local function client_key(client)
	local ok, id = pcall(function() return client:CharacterID(); end);
	if ok and id and id > 0 then return "c" .. id; end
	return "e" .. client:GetID();
end

local function count_set(set)
	local n = 0;
	for _ in pairs(set) do n = n + 1; end
	return n;
end

-- Add a client (non-GM) to the set. Returns true when it was new.
local function add_client(set, client)
	if not ok_obj(client) then return false; end
	local ok, gm = pcall(function() return client:Admin() >= 80; end);
	if ok and gm then return false; end
	local key = client_key(client);
	if set[key] then return false; end
	set[key] = client;
	return true;
end

-- Add the group and raid members of a client (clients only; the engine only lists members in the zone).
local function add_party_members(set, client)
	pcall(function()
		local grp = client:GetGroup();
		if ok_obj(grp) then
			for i = 0, 5 do
				local m = grp:GetMember(i);
				if ok_obj(m) and m:IsClient() then
					add_client(set, m:CastToClient());
				end
			end
		end
	end);
	pcall(function()
		local raid = client:GetRaid();
		if ok_obj(raid) then
			for i = 0, 71 do
				local m = raid:GetMember(i);
				if ok_obj(m) then
					add_client(set, m);
				end
			end
		end
	end);
end

-- Distinct clients fighting npc (hate list incl. pets/mercs as owners, plus their group/raid).
local function clients_for_npc(npc)
	local set = {};
	local ok = pcall(function()
		local hate = npc:GetHateList();
		for h in hate.entries do
			if h.valid then
				add_client(set, owning_client(h.ent));
			end
		end
	end);
	if not ok then set = {}; end

	if next(set) == nil then
		-- no hate list yet: clients near the npc
		pcall(function()
			local client_list = eq.get_entity_list():GetClientList();
			for client in client_list.entries do
				if client.valid and npc:CalculateDistance(client) <= party.SEED_RADIUS then
					add_client(set, client);
				end
			end
		end);
		return set;
	end

	local hated = {};
	for k, c in pairs(set) do hated[k] = c; end
	for _, c in pairs(hated) do
		add_party_members(set, c);
	end
	return set;
end

-- Number of players the encounter should be tuned for.
function party.size(npc)
	local count = 0;
	local instance_id = eq.get_zone_instance_id();
	if instance_id > 0 then
		local roster = eq.get_characters_in_instance(instance_id);
		if roster ~= nil then
			for _ in pairs(roster) do
				count = count + 1;
			end
		end
	elseif ok_obj(npc) then
		count = count_set(clients_for_npc(npc));
	end

	if count == 0 then
		count = clients_in_zone();
	end

	return count;
end

-- True for 1-2 players (plus any number of mercs and pets).
function party.small(npc)
	return party.size(npc) <= party.SMALL_PARTY_MAX;
end

-- Convenience: pick the small-party value or the full value.
function party.pick(small_value, full_value, npc)
	if party.small(npc) then
		return small_value;
	end
	return full_value;
end

-- Entity ids of every client, pet and merc on npc's hate list (array, possibly empty).
function party.hate_ids(npc)
	local ids = {};
	if not ok_obj(npc) then return ids; end
	pcall(function()
		local hate = npc:GetHateList();
		for h in hate.entries do
			if h.valid then
				local ent = h.ent;
				if ok_obj(ent) and (ent:IsClient() or ent:IsMerc() or ent:IsPet()) then
					ids[#ids + 1] = ent:GetID();
				end
			end
		end
	end);
	return ids;
end

-- UnStun each entity id that is still valid.
function party.unstun_ids(ids)
	if type(ids) ~= "table" then return; end
	local list = eq.get_entity_list();
	for _, id in ipairs(ids) do
		pcall(function()
			local m = list:GetMob(id);
			if ok_obj(m) then
				m:UnStun();
			end
		end);
	end
end

return party;
