-- EQS low-pop party helper: a raid, a group, or a solo player.
-- Upstream Underfoot raid admission assumes a raid of 6-54; EQS accepts any
-- party (1-54) and lets its leader or a solo player request the expedition.
local M = {}

function M.context(client)
    local ctx = { kind = "solo", leader = true, members = {}, count = 1 }
    if not client or not client.valid then
        return ctx
    end
    local raid = client:GetRaid()
    if raid.valid then
        ctx.kind = "raid"
        ctx.leader = raid:IsLeader(client)
        for i = 0, raid:RaidCount() - 1 do
            local member = raid:GetClientByIndex(i)
            if member and member.valid then
                ctx.members[#ctx.members + 1] = member:CharacterID()
            end
        end
    else
        local group = client:GetGroup()
        if group.valid then
            ctx.kind = "group"
            ctx.leader = group:IsLeader(client)
            for member in eq.get_entity_list():GetClientList().entries do
                if member and member.valid and group:IsGroupMember(member) then
                    ctx.members[#ctx.members + 1] = member:CharacterID()
                end
            end
        end
    end
    if #ctx.members == 0 then
        ctx.members[1] = client:CharacterID()
    end
    table.sort(ctx.members)
    ctx.count = #ctx.members
    return ctx
end

function M.csv(members)
    return table.concat(members, ",")
end

return M
