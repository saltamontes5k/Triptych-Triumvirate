local requester = require("rof2_dodh_spell_arc_requesters")

-- EQS custom task 500300: Kelliad trades a mask for four drachnid hearts.
-- The DoDH spell-arc requester (native 920236-920240) shares this NPC.
local LEGACY_TASK = 500300
local HEART_LEGACY = 83363
local HEART_STACK = 85029
local MASK_CASTER = 86766
local MASK_OTHER = 86765
local CASTER_CLASSES = {
    Class.CLERIC, Class.DRUID, Class.SHAMAN, Class.NECROMANCER,
    Class.WIZARD, Class.MAGICIAN, Class.ENCHANTER,
}

local function legacy_active(e)
    return e.other and e.other:IsTaskActive(LEGACY_TASK)
        and e.other:IsTaskActivityActive(LEGACY_TASK, 3)
end

local function caster_mask(e)
    for _, class_id in ipairs(CASTER_CLASSES) do
        if e.other:HasClassID(class_id) then return true end
    end
    return false
end

-- Charge-aware legacy hand-in: 83363 is non-stackable and 85029 stacks, so
-- count charges (the engine CheckHandin clamps each valid item to >= 1) and
-- require exactly four hearts in any mix. Callers always return the trade
-- remainder afterwards, including on failure.
local function legacy_handin(e)
    local offered, required, instances = {}, {}, {}
    local h1, h2 = 0, 0
    for slot = 1, 4 do
        local inst = e.trade["item" .. slot]
        if inst and inst.valid then
            instances[#instances + 1] = inst
            local id = inst:GetID()
            local count = inst:IsStackable() and math.max(1, inst:GetCharges() or 1) or 1
            local key = tostring(id)
            offered[key] = (offered[key] or 0) + count
            if id == HEART_LEGACY then
                h1 = h1 + count
            elseif id == HEART_STACK then
                h2 = h2 + count
            end
        end
    end
    for _, coin in ipairs({ "copper", "silver", "gold", "platinum" }) do
        local amount = e.trade[coin] or 0
        if amount > 0 then offered[coin] = amount end
    end
    if h1 + h2 < 4 then return false end
    local take1 = math.min(h1, 4)
    local take2 = 4 - take1
    if take1 > 0 then required[tostring(HEART_LEGACY)] = take1 end
    if take2 > 0 then required[tostring(HEART_STACK)] = take2 end
    if not e.self:CheckHandin(e.other, offered, required, instances) then
        return false
    end
    e.other:UpdateTaskActivity(LEGACY_TASK, 3, 1)
    if caster_mask(e) then
        e.self:Say("A proper ward against the depths. Wear it well.")
        e.other:SummonItem(MASK_CASTER)
    else
        e.self:Say("This mask has seen every scar this city can give. Make it yours.")
        e.other:SummonItem(MASK_OTHER)
    end
    return true
end

function event_say(e)
    requester.kelliad(e)
    if (e.message or ""):lower():find("hail", 1, true) and legacy_active(e) then
        e.self:Say("The hearts, friend. Hand me four drachnid hearts and the mask is yours.")
    end
end

function event_trade(e)
    if legacy_active(e) then legacy_handin(e) end
    e.self:ReturnHandinItems(e.other)
end
