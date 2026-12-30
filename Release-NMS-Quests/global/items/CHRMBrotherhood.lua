-- CHRMBrotherhood

-- A member shares a class with the owner when any of their classes match
-- (multiclass, fork fix F125); a bot or mercenary has its one class.
local function shares_class(member, owner)
    if member:IsClient() then
        local bit = require("bit")
        return bit.band(member:CastToClient():GetClassesBitmask(), owner:GetClassesBitmask()) ~= 0
    end
    return owner:HasClassID(member:GetClass())
end

function event_scale_calc(e)

    local playerrace = e.owner:GetRace();
    local group = e.owner:GetGroup();
    local member;
    local matchcount = 0;

    -- Group slots are 0-5 and GetMember returns an object even for an empty
    -- slot, so read all six and skip empty ones and the owner: up to five other
    -- members share class or race, and five matches give the full 1.0 scale.
    -- The old 1-6 loop skipped slot 0 (FORK_FIXES.md F120).
    if(group.valid) then
        for i = 0, 5 do
            member = group:GetMember(i);
            if(member.valid and member:GetID() ~= e.owner:GetID()) then
                if(shares_class(member, e.owner) or (member:GetRace() == playerrace)) then
                    matchcount = matchcount + 1
                end
            end
        end
    end

    e.self:SetScale(matchcount/5)

end
