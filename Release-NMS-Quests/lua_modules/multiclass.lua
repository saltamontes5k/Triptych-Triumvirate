-- multiclass.lua (fork fix F125, FORK_FIXES.md)
--
-- This server lets a character have more than one class, while Client:Class()
-- and GetClass() report only the primary one. A yes/no class check should use
-- client:HasClassID(Class.X). This module is for quests that hand out one
-- reward per class: it picks the class to reward, so a character whose primary
-- class is not on the quest's list, but whose second or third class is, still
-- gets the piece for that class, and nobody gets more than one.
local M = {}

-- Class names as Client:Class() returns them. The server spells class 5
-- "Shadowknight" or "Shadow Knight" depending on the rule
-- World:UseOldShadowKnightClassExport, so both are accepted.
M.ID = {
	["Warrior"] = 1, ["Cleric"] = 2, ["Paladin"] = 3, ["Ranger"] = 4,
	["Shadow Knight"] = 5, ["Shadowknight"] = 5, ["Druid"] = 6, ["Monk"] = 7,
	["Bard"] = 8, ["Rogue"] = 9, ["Shaman"] = 10, ["Necromancer"] = 11,
	["Wizard"] = 12, ["Magician"] = 13, ["Enchanter"] = 14, ["Beastlord"] = 15,
	["Berserker"] = 16,
}

-- The class id to reward from the list `ids`: the character's primary class
-- when it is on the list, otherwise the first id on the list that is one of
-- the character's other classes; nil when none is.
function M.pick_id(client, ids)
	local primary = client:GetClass()
	for _, id in ipairs(ids) do
		if id == primary then
			return id
		end
	end
	for _, id in ipairs(ids) do
		if client:HasClassID(id) then
			return id
		end
	end
	return nil
end

-- The same for a table keyed by class id (a reward table): returns the key.
function M.pick_key(client, by_class)
	local ids = {}
	for id in pairs(by_class) do
		ids[#ids + 1] = id
	end
	table.sort(ids)
	return M.pick_id(client, ids)
end

-- The same for a list of class names: returns the name from the list, so code
-- that compares against those names keeps working; nil when none matches.
function M.pick_name(client, names)
	local ids = {}
	for i, name in ipairs(names) do
		ids[i] = M.ID[name] or 0
	end
	local id = M.pick_id(client, ids)
	for i, name in ipairs(names) do
		if id ~= nil and ids[i] == id then
			return name
		end
	end
	return nil
end

return M
