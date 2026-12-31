-- Phara Dar (452150) -- merged: upstream Field of Scale native dispatcher
-- (ns-develop oldfieldofbone/452150.lua) + EQS custom "The Grand Illusion"
-- Bone Mask 80061 flow (local oldfieldofbone/452150.pl).
--
-- Native FoS path: rof2_sod_fieldofscale.say(e,'Phara',452150) handles the
-- original Phara dialogue/task selectors (hail/illusion, "see this through",
-- ribcage/foot/hand/skull => native tasks 920197-920210, refresh_illusion).
-- Inside the module it is gated on SodProgression:EnableFieldOfScaleSlice and
-- zone 452 instance version 0, so it no-ops otherwise.
--
-- EQS custom path: preserved hail dialogue and hand-in for the Bone Mask of
-- the Ancient Iksar (80061): an Iksar Ribcage (17381) + Skull of Commander
-- Koth (17382) are traded to Phara, who returns the mask, Tynoc faction
-- (1224 +300), 500000 exp and the yellow "Phara Dar grants you The Grand
-- Illusion." message. The legacy .pl used EVENT_ITEM; Lua's hand-in event is
-- event_trade. Both flows share this single event_say (no duplicate handler).
local SKULL = 17382
local RIBCAGE = 17381
local BONE_MASK = 80061
local TYNOC_FACTION = 1224

local function grand_illusion_handin(e)
    local offered, required, instances = {}, {}, {}
    for slot = 1, 4 do
        local inst = e.trade["item" .. slot]
        if inst and inst.valid then
            instances[#instances + 1] = inst
            local key = tostring(inst:GetID())
            offered[key] = (offered[key] or 0) + 1
        end
    end
    -- Exact hand-in: any coin makes the engine money check fail (Perl
    -- check_handin required no currencies); extras are returned below.
    for _, coin in ipairs({ "copper", "silver", "gold", "platinum" }) do
        local amount = e.trade[coin] or 0
        if amount > 0 then offered[coin] = amount end
    end
    required[tostring(SKULL)] = 1
    required[tostring(RIBCAGE)] = 1
    if not e.self:CheckHandin(e.other, offered, required, instances) then
        return false
    end
    e.other:SummonItem(BONE_MASK) -- Bone Mask of the Ancient Iksar (SummonApocItem)
    e.self:Say("It is done. Skull and ribcage knit together by dragonfire and memory -- wear it, and the age of the ancients wears you. The Herald of Scale will know your deeds as your legend grows in this field.")
    e.other:Message(15, "Phara Dar grants you The Grand Illusion.")
    -- quest::faction(1224, 300) -- Tynoc, Herald of Scale. No faction_association
    -- row exists for 1224, so RewardFaction equals the SetFactionLevel2 call.
    e.other:RewardFaction(TYNOC_FACTION, 300)
    e.other:AddEXP(500000)
    return true
end

function event_say(e)
    -- Upstream native Field of Scale dialogue/task offers.
    require("rof2_sod_fieldofscale").say(e, "Phara", 452150)
    -- EQS custom "The Grand Illusion" dialogue (from 452150.pl).
    if e.message and e.message:lower():find("hail", 1, true) then
        if e.other:CountItem(BONE_MASK) > 0 then
            e.self:Say("Wear the ancients' face well. Behind that mask the sarnak see only an old ghost of the ages -- walk their camps freely.")
        elseif e.other:CountItem(SKULL) > 0 and e.other:CountItem(RIBCAGE) > 0 then
            e.self:Say("You carry the old bones. Give them to me, and I will weave you the grand illusion.")
        else
            e.self:Say("The discordlings promised the sarnak an iksar empire, and the sarnak desecrate the bones of my people to hold it. Bring me the Skull of Commander Koth from the Kaesora road, and an Iksar Ribcage from the advisors who serve him, and I will show you the ancients' face.")
        end
    end
end

function event_trade(e)
    grand_illusion_handin(e)
    -- Return everything the hand-in did not consume (incl. failure/extras),
    -- matching plugin::check_handin's auto-return + plugin::return_items.
    e.self:ReturnHandinItems(e.other)
end
