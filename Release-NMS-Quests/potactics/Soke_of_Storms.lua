-- potactics: Soke of Storms — the DPS challenge in the blacksmith depths
-- (Bonzz pow.htm, PoP-ized: bleed him to 10% and live; then ask for the word.)
--
-- Fork fix (FORK_FIXES.md F27). Everything a challenger has done is kept in
-- per-character flags, so a reload or restart never makes anyone pay twice:
--   soke_challenge  paid: handed over Edmuund's Message (Soke keeps it)
--   soke_earned     stood in the fight when he yielded at a tenth
--   soke_done       was given Soke's Missive
-- Every paid challenger on his hate list when he yields earns the word once.
-- He stays yielded for RESET_MS so they can ask for it, then heals and is
-- ready for the next challenger.
local P = require("powar_shared")
local item_lib = require("items")

local EDMUUNDS_MESSAGE = 86294
local SOKES_MISSIVE = 86295
local RESET_MS = 60 * 1000

local yielded = false

local function reset(e)
  yielded = false
  e.self:SetInvul(false)
  e.self:SetSpecialAbility(SpecialAbility.immune_aggro, 0)
  e.self:SetSpecialAbility(SpecialAbility.immune_aggro_on, 0)
  e.self:SetHP(e.self:GetMaxHP())
  eq.set_next_hp_event(10) -- event_hp only fires once armed
end

local function is_challenger(c)
  return P.flagged(c, "soke_challenge") and not P.flagged(c, "soke_earned") and not P.flagged(c, "soke_done")
end

function event_spawn(e)
  reset(e)
end

function event_say(e)
  local c = e.other
  if e.message:findi("hail") then
    if P.flagged(c, "soke_done") then
      P.say(e, "The goblin polishes a hammer that has never struck anything slowly. 'The missive flew. Tell Edmuund the storm keeps its word.'")
    elseif P.flagged(c, "soke_earned") then
      P.say(e, "The goblin grins through broken teeth. 'Still standing? Then you have earned the word. Say message, and carry it.'")
    elseif P.flagged(c, "soke_challenge") then
      P.say(e, "The goblin measures you with a smith's eye. 'The message is mine until you bleed me to a tenth and live. Swing harder.'")
    else
      P.say(e, "The goblin measures you with a smith's eye. 'Edmuund sends another, does he? Hand over the message - I keep it - and if you can bleed me to a tenth and live, the word is yours.'")
    end
  elseif e.message:findi("message") then
    if P.flagged(c, "soke_earned") and not P.flagged(c, "soke_done") then
      P.set(c, "soke_done", "1")
      c:SummonItem(SOKES_MISSIVE)
      P.say(e, "'The storm keeps its word,' tell him. And tell him the goblin of the depths is still the better smith.")
    elseif P.flagged(c, "soke_done") and c:CountItem(SOKES_MISSIVE) == 0 and P.get(c, "edmuund_stage") == "4" then
      -- the word was earned once; a lost missive is replaced, not re-earned
      c:SummonItem(SOKES_MISSIVE)
      P.say(e, "Lost it already? The word is still yours. Carry it more carefully this time.")
    end
  end
end

function event_trade(e)
  local c = e.other
  -- The message is taken once, from a player who has not paid yet.
  if not P.flagged(c, "soke_challenge") and item_lib.check_turn_in(e.trade, { item1 = EDMUUNDS_MESSAGE }) then
    P.set(c, "soke_challenge", "1")
    e.self:Emote("tucks the message into a storm-proof pouch and rolls his shoulders.")
    e.self:Shout("THEN BLEED ME, LITTLE STORM! TENTH PART ONLY - AND STAND IN THE AFTER!")
  else
    item_lib.return_items(e.self, e.other, e.trade)
    if P.flagged(c, "soke_done") or P.flagged(c, "soke_earned") then
      P.say(e, "Already earned. Ask me for the message.")
    elseif P.flagged(c, "soke_challenge") then
      P.say(e, "I have your message already. Bleed me to a tenth and live - that is the whole price.")
    end
  end
end

function event_combat(e)
  -- the HP event fires once; arm it again for each new attempt
  if e.joined and not yielded then
    eq.set_next_hp_event(10)
  end
end

function event_hp(e)
  -- EVENT_HP carries only hp_event (no attacker), so look for paid
  -- challengers on the hate list instead.
  if yielded or e.hp_event ~= 10 then return end
  local credited = false
  for entry in e.self:GetHateList().entries do
    local m = entry.ent
    if m.valid and m:IsClient() then
      local c = m:CastToClient()
      if is_challenger(c) then
        P.set(c, "soke_earned", "1")
        credited = true
      end
    end
  end
  if credited then
    yielded = true
    e.self:SetInvul(true)
    e.self:WipeHateList()
    e.self:SetSpecialAbility(SpecialAbility.immune_aggro, 1)
    e.self:SetSpecialAbility(SpecialAbility.immune_aggro_on, 1)
    e.self:Emote("raises both hands, grinning, blood and sparks everywhere. 'ENOUGH! The tenth part is reached - and you stand in the after.'")
    eq.set_timer("ready_again", RESET_MS)
  end
end

function event_timer(e)
  if e.timer == "ready_again" then
    eq.stop_timer("ready_again")
    reset(e)
    e.self:Emote("wipes the soot from his hammer and squares up again. 'Next storm!'")
  end
end
