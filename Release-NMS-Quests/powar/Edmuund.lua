-- powar: Edmuund — the giant who tests the worthy
-- (PoP-ized: the Frostcrypt leg is replaced — Gorod's Medallion and
-- Aelfgir's Signet Ring drop from Icecore in the Plane of Nightmare.)
local P = require("powar_shared")
local item_lib = require("items")

local HEART = 86290          -- Heart of the Colossus
local CHAMPION_BLADE = 86291 -- Champion Blade
local DISPLAY_CASE = 86296
local SEALED_CASE = 86297
local MEDALLION = 86292      -- Gorod's Medallion
local SIGNET_RING = 86293    -- Aelfgir's Signet Ring
local EDMUUNDS_MESSAGE = 86294
local SOKES_MISSIVE = 86295

local function edmuund_stage(c) return tonumber(P.get(c, "edmuund_stage")) or 0 end

-- Stage 5 (fork fix, FORK_FIXES.md F27): the missive is delivered and the test
-- is pending until Edmuund the Bold falls (his death sets the stage back to 0
-- and the "edmuund" flag), so a wipe or a restart can call him again.
-- Second pass (F27/F100): the Bold belongs to the challenger who called him (his
-- character id in the "challenger" entity variable), and his death credits
-- that challenger, not whoever topped the damage (a helper, or a bot standing
-- in for its owner's group). A second caller cannot take over a Bold already
-- in the room. Returns true when the caller's own test is in the room.
local function call_the_test(e, c)
  local mine = tostring(c:CharacterID())
  local bold = eq.get_entity_list():GetNPCByNPCTypeID(P.NPC.edmuund_bold)
  if bold.valid then
    if bold:GetEntityVariable("challenger") == mine then
      return true
    end
    P.say(e, "Another's test already walks this room. Wait until it is decided, then say 'test'.")
    return false
  end
  bold = eq.unique_spawn(P.NPC.edmuund_bold, 0, 0, e.self:GetX() - 30, e.self:GetY() - 30, e.self:GetZ(), 0)
  if bold.valid then
    bold:SetEntityVariable("challenger", mine)
  end
  return bold.valid
end

function event_say(e)
  local c = e.other
  local standing, _ = P.standing(c, "tamrel")
  local stage = edmuund_stage(c)
  if e.message:findi("hail") then
    if P.flagged(c, "edmuund") then
      P.say(e, "The giant inclines his head, one soldier to another.")
    elseif not P.flagged(c, "mines") then
      P.say(e, "Edmuund looks through you.")
    elseif e.message:findi("worthy") or standing >= 50 then
      if stage == 0 then
        P.say(e, "You wish to be tested? Then say 'test'. My terms: my old display case refilled, a debt repaid, and a message delivered — in that order, and all of it in Rulnavis' own house.")
      elseif stage == 1 then
        P.say(e, "Four Hearts of the Colossus, from the colossi at the back wall of the Field of Blood. The case is empty; my honor is not.")
      elseif stage == 2 then
        P.say(e, "The case is sealed and given. Now the debt: my medallion, Gorod's Medallion, lies frozen in the Plane of Nightmare — an Icecore wears it like a trophy. Bring the medallion and the Aelfgir's Signet Ring from the same beast.")
      elseif stage == 3 then
        P.say(e, "My thanks. Now the message: take Edmuund's Message to Soke of Storms — a goblin in the blacksmith depths of the Plane of Tactics. He owes me a word, and the word must be earned.")
      elseif stage == 4 then
        P.say(e, "The missive! Give it here — and stand back. If Soke spoke truly, my test walks through that door in moments.")
      elseif stage == 5 then
        P.say(e, "Your test still waits for you. Say 'test' and I will send it in again.")
      end
    else
      P.say(e, "Edmuund looks through you. Come back when Tamrel calls you warm.")
    end
  elseif e.message:findi("test") and stage == 0 and standing >= 50 then
    P.set(c, "edmuund_stage", "1")
    P.say(e, "Then the test begins. Four Hearts of the Colossus — the colossi at the back wall of the Field of Blood. Bring them.")
  elseif e.message:findi("test") and stage == 5 then
    if call_the_test(e, c) then
      P.say(e, "Then face it. The strongest version of you, as promised.")
    end
  end
end

function event_trade(e)
  local c = e.other
  local stage = edmuund_stage(c)
  if stage == 1 and item_lib.check_turn_in(e.trade, { item1 = HEART, item2 = HEART, item3 = HEART, item4 = HEART }) then
    P.set(c, "edmuund_stage", "2")
    e.other:SummonItem(DISPLAY_CASE)
    P.say(e, "Four hearts, heavy as the war. Here is my old display case - fill it with four Champion Blades from a Gindan Champion's rack and bring the filled case back to me. A giant collects, it is true. Even ones who lose their wars.")
  elseif stage == 2 and c:HasItem(DISPLAY_CASE)
      and item_lib.check_turn_in(e.trade, { item1 = CHAMPION_BLADE, item2 = CHAMPION_BLADE, item3 = CHAMPION_BLADE, item4 = CHAMPION_BLADE }) then
    c:RemoveItem(DISPLAY_CASE, 1)
    e.other:SummonItem(SEALED_CASE)
    P.set(c, "edmuund_stage", "3")
    P.say(e, "The blades fit like they never left. Sealed, and mine again - keep it safe. Now the debt, as I said: Gorod's Medallion and Aelfgir's Signet Ring - an Icecore in the Plane of Nightmare wears them both.")
  elseif stage == 3 and item_lib.check_turn_in(e.trade, { item1 = MEDALLION, item2 = SIGNET_RING, item3 = SEALED_CASE }) then
    P.set(c, "edmuund_stage", "4")
    e.other:SummonItem(EDMUUNDS_MESSAGE)
    P.say(e, "Gorod's medallion, home at last, and my case with it. One more errand, and it is the strangest: carry my message to Soke of Storms in the blacksmith depths of the Plane of Tactics. He will make you earn the reply.")
  elseif stage == 4 and P.flagged(c, "soke_done") and item_lib.check_turn_in(e.trade, { item1 = SOKES_MISSIVE }) then
    -- Soke keeps Edmuund's Message when the challenge starts, so the missive
    -- alone completes the errand; soke_done proves it was earned.
    P.set(c, "edmuund_stage", "5")
    e.self:Emote("reads the missive, bellows with laughter, and strides out of the room.")
    if call_the_test(e, c) then
      P.say(e, "Soke's word, earned and delivered! Then the test is simple at last: I have told the room to send in the strongest version of you. Defeat it, and you are worthy in every book that matters.")
    else
      P.say(e, "Soke's word, earned and delivered! Your test will come when the room is free: say 'test' then.")
    end
  else
    item_lib.return_items(e.self, e.other, e.trade)
  end
end
