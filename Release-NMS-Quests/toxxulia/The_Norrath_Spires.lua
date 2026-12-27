-- The_Norrath_Spires (414092), new Toxxulia Forest: marks a player standing in
-- the circle of spires, which player.lua checks when the portal to Luclin opens.
-- Same as tox/The_Norrath_Spires.lua (fork fix F135), without its flavor-cast
-- signal handler: nothing in this zone signals the spires, and that handler
-- calls eq.SelfCast, which does not exist.
function event_spawn(e)
	local xloc = e.self:GetX();
	local yloc = e.self:GetY();
	eq.set_proximity(xloc - 120, xloc + 120, yloc - 120, yloc + 120);
end

function event_enter(e)
	eq.set_global("spire_tox","1",1,"F"); -- when we enter the spires, set global true.
end

function event_exit(e)
	eq.delete_global("spire_tox");
end
