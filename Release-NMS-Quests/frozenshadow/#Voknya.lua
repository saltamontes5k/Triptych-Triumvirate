-- Named exactly as the NPC (fork fix F122): as Voknya.lua it never loaded.
function event_death_complete(e)
    local random_result = math.random(100);
	if random_result <= 5 then
        eq.spawn2(111143,0,0,e.self:GetX(),e.self:GetY(),e.self:GetZ(),e.self:GetHeading()):AddToHateList(e.other,1); -- NPC: #an_enraged_relative
    end
end

function event_trade(e)
	local item_lib = require("items");
	item_lib.return_items(e.self, e.other, e.trade)
end