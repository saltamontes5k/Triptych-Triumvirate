-- Dreadspire public-zone Cataloguer (351096, spawn 101651).
-- The parent name-keyed script grants the Study of Mystical Vision from the
-- legacy task 505746, while the RoF2 key_tasks.cataloguer handler depends on a
-- shared-task receipt lookup that returns nothing for a freshly created task.
-- Implement the guide step directly against the live task ids so "Check Out a
-- Library Book" can actually be progressed through the NPC.
function event_say(e)
    local client = e.other
    local zone = eq.get_zone()
    if zone:GetZoneID() ~= 351 or zone:GetInstanceVersion() ~= 0
        or zone:GetInstanceID() ~= 0 then return end
    if e.self:GetNPCTypeID() ~= 351096 or e.self:GetSpawnPointID() ~= 101651 then return end
    if not client:IsTaskActive(920280) or not client:IsTaskCompleted(505745) then return end

    local words = e.message:lower()
    if words:find("hail") then
        e.self:Say("Tell me I seek a study of mystical vision.")
    elseif words:find("i seek a study of mystical vision") then
        if client:CountItem(88007) == 0 then
            client:SummonItem(88007, 1)
        end
        if client:CountItem(88007) > 0 and client:IsTaskActivityActive(920280, 0) then
            client:UpdateTaskActivity(920280, 0, 1)
        end
        e.self:Say("A study of mystical vision, is it? Take it - and do not dog-ear the pages. Treddlehoop will be expecting you.")
    end
end
