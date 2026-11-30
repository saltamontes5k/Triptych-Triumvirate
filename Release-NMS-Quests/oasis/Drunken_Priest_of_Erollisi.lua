-- Drunken Priest of Erollisi -- dockside weddings at the Oasis barge landing.
-- Content: v534 (NPC 344900; items 713001 Devoted Heart, 713002 Ring of the Beloved).
--
-- Two bottles of Kalish and a pair of Silver Rings buy the ceremony. Both
-- players then say "I do" near the priest; the priest marries them (the
-- marriage itself is the NMS_MarriageSpouse character bucket, see
-- zone/nms_marriage.cpp). Each wedded player who hails him afterwards receives
-- the two ceremony gifts once: a Devoted Heart clicky (Potion of Adventure XP
-- bonus and Erollisi nimbus, once a day) and a Ring of the Beloved (port to
-- your spouse, five minutes, progression-gated).

local KALISH         = 13016
local SILVER_RING    = 10038
local DEVOTED_HEART  = 713001
local BELOVED_RING   = 713002
local NEED_KALISH    = 2
local NEED_RINGS     = 2
local CEREMONY_RANGE = 60
local CEREMONY_SECONDS = 600
local GIFT_BUCKET    = "NMS_WeddingGiftGiven"

local ceremony = nil

local function ClientByCharID(char_id)
	return eq.get_entity_list():GetClientByCharID(char_id)
end

local function NearestUnwedClient(npc, asker)
	local nearest = nil
	local best = CEREMONY_RANGE
	local list = eq.get_entity_list():GetClientList()
	if list then
		for client in list.entries do
			if client:GetID() ~= asker:GetID() and client:InZone() then
				local distance = npc:CalculateDistance(client)
				if distance and distance < best and not client:IsMarried() then
					nearest = client
					best = distance
				end
			end
		end
	end
	return nearest
end

local function ClearCeremony()
	ceremony = nil
	eq.stop_timer("ceremony_expire")
end

local function GiveGifts(client)
	if client:GetBucket(GIFT_BUCKET) ~= "" or not client:IsMarried() then
		return
	end
	client:SetBucket(GIFT_BUCKET, "1")
	client:SummonItem(DEVOTED_HEART)
	client:SummonItem(BELOVED_RING)
	client:Message(15, "The Drunken Priest of Erollisi presses a warm heart and a silver ring into your hands. \"For the two of you,\" he slurs, \"and for the road home.\"")
end

function event_spawn(e)
	ceremony = nil
end

function event_say(e)
	if e.message:findi("hail") then
		if e.other:IsMarried() then
			GiveGifts(e.other)
			e.self:Say("Ahh, the newly wed! Come back for a blessing, have ye? May Erollisi keep that ring warm.")
		else
			e.self:Say("Hic... a wedding? A wedding! Two bottles of Kalish and a pair of silver rings, that is all it takes. The Kalish for me, the rings for you. Bring your betrothed close and give me the goods.")
		end
	elseif e.message:findi("i do") then
		if not ceremony or ceremony.expires < os.time() then
			ClearCeremony()
			e.self:Say("I do? I do what? There is no wedding here, friend. Hic.")
			return
		end
		local char_id = e.other:CharacterID()
		if char_id ~= ceremony.a_char and char_id ~= ceremony.b_char then
			e.self:Say("Not your wedding, friend. Let the two of them speak.")
			return
		end
		if char_id == ceremony.a_char then
			ceremony.a_said = true
		else
			ceremony.b_said = true
		end
		if not (ceremony.a_said and ceremony.b_said) then
			e.self:Say("Hic... and the other? Both hearts must speak.")
			return
		end
		local a = ClientByCharID(ceremony.a_char)
		local b = ClientByCharID(ceremony.b_char)
		if not a or not b or a:CalculateDistance(b) > CEREMONY_RANGE then
			ClearCeremony()
			e.self:Say("Get back here, you two! I cannot marry a memory and a rumour.")
			return
		end
		if a:MarryTo(b) then
			e.self:Say(string.format("By the heart of Erollisi, I bind %s and %s! Hic... may your love be as endless as my tab.", a:GetCleanName(), b:GetCleanName()))
			eq.zone_emote(MT.Yellow, string.format("%s and %s have been married at the docks of Oasis.", a:GetCleanName(), b:GetCleanName()))
		else
			e.self:Say("Hic... one of you is already spoken for. I do not do that sort of wedding.")
		end
		ClearCeremony()
	end
end

function event_trade(e)
	local item_lib = require("items")
	if e.other:IsMarried() then
		e.self:Say("You are already married, friend. Hic. Divorce first, then we will talk.")
		item_lib.return_items(e.self, e.other, e.trade)
		return
	end

	local partner = NearestUnwedClient(e.self, e.other)
	if not partner then
		e.self:Say("Where is the other half? Bring your betrothed close, then give me the goods. Hic.")
		item_lib.return_items(e.self, e.other, e.trade)
		return
	end

	if not item_lib.check_turn_in(e.trade, {item1 = KALISH, item2 = KALISH, item3 = SILVER_RING, item4 = SILVER_RING}) then
		e.self:Say("That is not the price, friend. Two bottles of Kalish and two silver rings. Hic.")
		item_lib.return_items(e.self, e.other, e.trade)
		return
	end

	ceremony = {
		a_char = e.other:CharacterID(),
		b_char = partner:CharacterID(),
		a_said = false,
		b_said = false,
		expires = os.time() + CEREMONY_SECONDS,
	}
	e.self:Say(string.format("Hic! Then it is settled. %s and %s, look at each other and both say 'I do'.", e.other:GetCleanName(), partner:GetCleanName()))
	eq.set_timer("ceremony_expire", CEREMONY_SECONDS * 1000)
end

function event_timer(e)
	if e.timer == "ceremony_expire" then
		ClearCeremony()
	end
end
