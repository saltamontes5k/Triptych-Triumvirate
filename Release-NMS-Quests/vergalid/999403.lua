-- Velosk (999403), Vergalid Mines. Carries the Skull of Velosk (64103) that
-- the Breath of Draton`ra XIV and Breath of Osh`vir XIV tasks (600262, 600264)
-- ask players to loot: release-2026-12-01 has no loot row for the skull, so
-- the rank could not be earned (fork fix F122, second pass).
function event_spawn(e)
	e.self:AddItem(64103, 1) -- Skull of Velosk
end
