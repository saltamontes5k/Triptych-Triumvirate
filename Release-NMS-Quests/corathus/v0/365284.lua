local key_tasks = require("rof2_dodh_public_key_tasks")
local requesters = require("rof2_dodh_requesters")
local dodh = require("dodh_helper")
local item_lib = require("items")

function event_say(e)
    if not key_tasks.treddle(e) then requesters.say(e) end
end

-- This ID-keyed v0 script shadows the parent name-keyed #Treddlehoop.lua,
-- which owns every turn-in in the Rasper's Realm Dreadspire/Monocle chain.
-- Restore those hand-ins against the live task ids; without them items are
-- returned with "I have no need for this" and the guide cannot be followed.
local SCAVENGER = dodh.tasks.scavenger_hunting

local function reward_once(client, npc, flag, item_id, text)
    if (tonumber(client:GetBucket(flag)) or 0) ~= 0 then return end
    client:SetBucket(flag, "1")
    if not client:HasItem(item_id) then
        client:SummonFixedItem(item_id)
    end
    npc:Say(text)
end

function event_trade(e)
    local c = e.other

    -- Scavenger Hunting: curios -> Signature Monocle
    if c:IsTaskActive(SCAVENGER) or c:IsTaskCompleted(SCAVENGER) then
        local accepted = false
        if item_lib.check_turn_in(e.trade, { item1 = dodh.items.tentacle_cluster }) then
            c:UpdateTaskActivity(SCAVENGER, 3, 1)
            accepted = true
        elseif item_lib.check_turn_in(e.trade, { item1 = dodh.items.silk_gland }) then
            c:UpdateTaskActivity(SCAVENGER, 4, 1)
            accepted = true
        elseif item_lib.check_turn_in(e.trade, { item1 = dodh.items.chopping_sword }) then
            c:UpdateTaskActivity(SCAVENGER, 5, 1)
            accepted = true
        end
        if accepted then
            e.self:Say("A curious piece - accepted. The rest, when you find them.")
            if c:IsTaskCompleted(SCAVENGER) then
                reward_once(c, e.self, "dodh.reward." .. tostring(SCAVENGER),
                    dodh.items.monocle_signature,
                    "Tentacle, silk, and swords - a fine haul! Here is my Signature Monocle.")
            end
            return
        end
    end

    -- Check Out a Library Book: Study + Shard -> Polished Mystical Glass Shard
    if item_lib.check_turn_in(e.trade, { item1 = dodh.items.study_mystical_vision, item2 = dodh.items.shard_mystical_glass }) then
        if c:IsTaskActive(920280) or c:IsTaskCompleted(920280) then
            c:UpdateTaskActivity(920280, 1, 1)
            reward_once(c, e.self, "dodh.reward.920280", dodh.items.polished_glass_shard,
                "The study, and the shard. Ah yes - there. A Polished Mystical Glass Shard.")
        else
            e.self:Say("I have no task for you. Keep your study.")
            c:SummonFixedItem(dodh.items.study_mystical_vision)
        end
        return
    end

    -- Eyes Wide Open: slurry + eyepatch + polished shard -> Blurry Lens
    if item_lib.check_turn_in(e.trade, {
        item1 = dodh.items.crypt_blood_slurry,
        item2 = dodh.items.bloody_cloth_eyepatch,
        item3 = dodh.items.polished_glass_shard,
    }) then
        if c:IsTaskActive(920281) or c:IsTaskCompleted(920281) then
            c:UpdateTaskActivity(920281, 1, 1)
            c:UpdateTaskActivity(920281, 3, 1)
            reward_once(c, e.self, "dodh.reward.920281", dodh.items.blurry_lens,
                "The slurry, the patch and the shard - that gives me a Blurry Lens.")
        else
            e.self:Say("I have no use for these yet.")
        end
        return
    end

    -- Monocle of Blood: Lens of Eye-Glass + seeing device -> Monocle of Blood
    if item_lib.check_turn_in(e.trade, { item1 = dodh.items.lens_of_eye_glass, item2 = dodh.items.treddlehoop_device }) then
        reward_once(c, e.self, "dodh.reward.monocle", dodh.items.monocle_of_blood,
            "The lens and the device, together as one. There! The Monocle of Blood.")
        return
    end

    item_lib.return_items(e.self, c, e.trade)
end
