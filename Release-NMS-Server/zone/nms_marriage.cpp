// nms_marriage.cpp -- marriage state, spouse consider and divorce prompts.
//
// Marriage is a relationship, not a faction: a faction is one scalar per
// character standing, and this server's player con never consults faction_list
// (GetFactionLevel is only called for NPC targets). A per-couple faction would
// therefore need one row per ordered pair and a shared-memory rebuild at every
// wedding, which is disqualifying for a player-run ceremony.
//
// State is a per-character data bucket, NMS_MarriageSpouse, holding the spouse's
// charid. Storing the charid (not the name) means a rename cannot desync the
// bond, and the same store ShroudReturnPos uses needs no table, migration or
// boot. The ceremony writes both sides in one step; divorce clears both sides.
//
// The considerer's own bucket is authoritative. The consider path reads the
// zone-in cache (m_spouse_charid) and never queries the database; commands and
// the ceremony refresh the cache in-process. A spouse in another zone sees a
// divorce when they next zone in (the bucket row is already deleted) -- the same
// staleness trade-off the friend list accepts.

#include "../common/global_define.h"
#include "../common/data_bucket.h"
#include "../common/eqemu_logsys.h"
#include "../common/repositories/character_data_repository.h"
#include "../common/rulesys.h"
#include "../common/strings.h"

#include <fmt/format.h>

#include <ctime>
#include <map>
#include <vector>

#include "client.h"
#include "entity.h"
#include "nms_marriage.h"

namespace {
constexpr const char *kSpouseBucket    = "NMS_MarriageSpouse";
constexpr const char *kGiftGivenBucket = "NMS_WeddingGiftGiven";
// Set on a spouse who was in another zone (or offline) when the divorce
// happened; their gifts are reclaimed on their next zone-in.
constexpr const char *kGiftStripBucket = "NMS_WeddingGiftStrip";

bool IsWeddingGift(uint32 item_id)
{
	return item_id == DEVOTED_HEART_ITEM_ID || item_id == WEDDING_RING_ITEM_ID;
}

// A confirmation dies after this many seconds so a stray second /divorce an hour
// later cannot finish the sequence.
constexpr uint32 kDivorcePromptTimeoutSeconds = 60;

DataBucketKey SpouseBucketKey(uint32 charid)
{
	DataBucketKey key{};
	key.key          = kSpouseBucket;
	key.character_id = charid;
	return key;
}

struct DivorcePrompt {
	uint32 target_charid = 0;
	uint32 at            = 0;
	uint8  step          = 0;
};

// Per-issuer prompt state; transient, so it lives here instead of on Client.
std::map<uint32, DivorcePrompt> s_divorce_prompts;
} // namespace

uint32 Marriage::GetSpouseCharid(uint32 charid)
{
	if (!charid) {
		return 0;
	}

	const auto bucket = DataBucket::GetData(SpouseBucketKey(charid));
	if (bucket.value.empty()) {
		return 0;
	}

	return Strings::ToUnsignedInt(bucket.value);
}

bool Marriage::IsMarried(uint32 charid)
{
	return GetSpouseCharid(charid) != 0;
}

Client *Marriage::SpouseInZone(Client *c)
{
	if (!c) {
		return nullptr;
	}

	const uint32 spouse = c->MarriageSpouseCharid() ? c->MarriageSpouseCharid() : GetSpouseCharid(c->CharacterID());
	return spouse ? entity_list.GetClientByCharID(spouse) : nullptr;
}

bool Marriage::Marry(Client *a, Client *b)
{
	if (!a || !b || a == b || !a->CharacterID() || !b->CharacterID()) {
		if (a) {
			a->Message(Chat::Yellow, "A marriage needs two different characters.");
		}
		return false;
	}

	const uint32 a_spouse = GetSpouseCharid(a->CharacterID());
	const uint32 b_spouse = GetSpouseCharid(b->CharacterID());
	if (a_spouse || b_spouse) {
		a->Message(
			Chat::Yellow,
			fmt::format(
				"{} is already married.",
				a_spouse ? a->GetCleanName() : b->GetCleanName()
			).c_str()
		);
		return false;
	}

	a->SetMarriageSpouseCharid(b->CharacterID());
	b->SetMarriageSpouseCharid(a->CharacterID());

	a->Message(Chat::Yellow, fmt::format("You are now married to {}.", b->GetCleanName()).c_str());
	b->Message(Chat::Yellow, fmt::format("You are now married to {}.", a->GetCleanName()).c_str());

	return true;
}

bool Marriage::Divorce(Client *c)
{
	if (!c || !c->CharacterID()) {
		return false;
	}

	const uint32 charid = c->CharacterID();
	const uint32 spouse = c->MarriageSpouseCharid() ? c->MarriageSpouseCharid() : GetSpouseCharid(charid);
	if (!spouse) {
		c->Message(Chat::Yellow, "You are not married.");
		return false;
	}

	// Clear the other side first: they may be offline or in another zone, in
	// which case only the bucket row is cleared and their consider cache and the
	// gift reclaim happen on their next zone-in.
	if (Client *spouse_client = entity_list.GetClientByCharID(spouse)) {
		spouse_client->ClearMarriageSpouse();
		spouse_client->ReclaimWeddingGifts();
		spouse_client->Message(Chat::Yellow, fmt::format("You are no longer married to {}.", c->GetCleanName()).c_str());
	} else {
		DataBucket::DeleteData(SpouseBucketKey(spouse));

		DataBucketKey gift_key{};
		gift_key.key          = kGiftGivenBucket;
		gift_key.character_id = spouse;
		DataBucket::DeleteData(gift_key);

		DataBucketKey strip_key{};
		strip_key.key          = kGiftStripBucket;
		strip_key.character_id = spouse;
		strip_key.value        = "1";
		DataBucket::SetData(strip_key);
	}

	c->ClearMarriageSpouse();
	c->ReclaimWeddingGifts();
	c->Message(Chat::Yellow, "You are no longer married. The ceremony gifts have been reclaimed.");

	return true;
}

uint8 Marriage::AdvanceDivorcePrompt(Client *issuer, Client *target)
{
	if (!issuer || !target || !issuer->CharacterID() || !target->CharacterID()) {
		return 0;
	}

	const uint32 now = static_cast<uint32>(std::time(nullptr));
	auto it = s_divorce_prompts.find(issuer->CharacterID());

	if (it != s_divorce_prompts.end()) {
		if (it->second.target_charid != target->CharacterID() || now - it->second.at > kDivorcePromptTimeoutSeconds) {
			s_divorce_prompts.erase(it);
		}
	}

	auto &prompt = s_divorce_prompts[issuer->CharacterID()];
	prompt.target_charid = target->CharacterID();
	prompt.at            = now;
	prompt.step          = static_cast<uint8>(prompt.step + 1);

	if (prompt.step >= 3) {
		s_divorce_prompts.erase(issuer->CharacterID());
		return 3;
	}

	return prompt.step;
}

void Marriage::ClearDivorcePrompt(Client *issuer)
{
	if (!issuer) {
		return;
	}
	s_divorce_prompts.erase(issuer->CharacterID());
}

bool Marriage::CanEnterZone(Client *c, uint32 zone_id)
{
	if (!c) {
		return false;
	}
	if (!zone_id) {
		return false;
	}
	if (c->Admin() >= AccountStatus::Steward) {
		return true;
	}

	// GM/staff-only zones first.
	auto zone_rows = database.QueryDatabase(
		fmt::format("SELECT min_status FROM zone WHERE zoneidnumber = {} AND version = 0 LIMIT 1", zone_id)
	);
	if (zone_rows.Success() && zone_rows.RowCount() > 0 && zone_rows.begin()[0]) {
		if (c->Admin() < Strings::ToInt(zone_rows.begin()[0])) {
			return false;
		}
	}

	// Expansion gate: zones outside the atlas are ungated (same rule the Perl
	// plugin uses -- wedding chapel, housing, tutorial and misc zones).
	auto atlas_rows = database.QueryDatabase(
		fmt::format("SELECT flag_id FROM progression_atlas WHERE zone_id = {} LIMIT 1", zone_id)
	);
	if (!atlas_rows.Success() || atlas_rows.RowCount() == 0 || !atlas_rows.begin()[0]) {
		return true;
	}

	const uint32 flag_id = Strings::ToUnsignedInt(atlas_rows.begin()[0]);

	auto flag_rows = database.QueryDatabase(
		fmt::format("SELECT name FROM progression_flags WHERE id = {} LIMIT 1", flag_id)
	);
	if (!flag_rows.Success() || flag_rows.RowCount() == 0 || !flag_rows.begin()[0]) {
		return true;
	}

	const std::string flag = flag_rows.begin()[0];

	auto objective_rows = database.QueryDatabase(
		fmt::format("SELECT name FROM progression_stages WHERE flag_id = {}", flag_id)
	);
	if (!objective_rows.Success() || objective_rows.RowCount() == 0) {
		return true;
	}

	// Per-account progress flag written by NMS_progression_utils.pl:
	// "<accountid>-progress-flag-<FLAG>" = "objective=1;objective2=1;..."
	const std::string progress = DataBucket::GetData(
		fmt::format("{}-progress-flag-{}", c->AccountID(), flag)
	);
	if (progress.empty()) {
		return false;
	}

	for (auto row = objective_rows.begin(); row != objective_rows.end(); ++row) {
		if (!row[0] || !row[0][0]) {
			continue;
		}
		const std::string objective = Strings::ToLower(row[0]);
		bool met = false;
		for (const auto &pair : Strings::Split(progress, ";")) {
			const auto eq = pair.find('=');
			if (eq == std::string::npos) {
				continue;
			}
			if (Strings::ToLower(pair.substr(0, eq)) == objective && pair.substr(eq + 1) == "1") {
				met = true;
				break;
			}
		}
		if (!met) {
			return false;
		}
	}

	return true;
}

bool Marriage::TryWeddingRingClick(Client *c, uint32 item_id)
{
	if (!c || item_id != WEDDING_RING_ITEM_ID) {
		return false;
	}

	const uint32 spouse = c->MarriageSpouseCharid() ? c->MarriageSpouseCharid() : GetSpouseCharid(c->CharacterID());
	if (!spouse) {
		c->Message(Chat::Yellow, "The ring lies cold in your hand -- you are not married.");
		return true;
	}

	const uint32 remaining = c->GetItemCooldown(item_id);
	if (remaining > 0) {
		c->Message(Chat::Yellow, fmt::format("The ring is still warm from your last journey ({} seconds).", remaining).c_str());
		return true;
	}

	const auto spouse_char = CharacterDataRepository::FindOne(database, spouse);
	if (!spouse_char.id) {
		c->Message(Chat::Yellow, "The ring finds no one on the other side.");
		return true;
	}

	const uint32 now = static_cast<uint32>(std::time(nullptr));
	if (spouse_char.last_login == 0 || now > spouse_char.last_login + 600) {
		c->Message(Chat::Yellow, fmt::format("{} is not in Norrath right now.", spouse_char.name).c_str());
		return true;
	}

	if (!CanEnterZone(c, spouse_char.zone_id)) {
		c->Message(
			Chat::Yellow,
			fmt::format("The ring tugs toward {}, but you are not yet ready to travel there.", spouse_char.name).c_str()
		);
		return true;
	}

	c->SetItemCooldown(item_id, false, WEDDING_RING_RECAST_S);

	if (!c->GotoPlayer(spouse_char.name)) {
		c->Message(Chat::Yellow, "The ring's pull fades -- the way to your beloved is closed.");
		return true;
	}

	c->Message(Chat::Yellow, fmt::format("The ring pulls you to {}.", spouse_char.name).c_str());
	return true;
}

void Client::ReclaimWeddingGifts()
{
	if (!CharacterID()) {
		return;
	}

	// Every slot the inventory helper exposes: worn, general, bag and bank.
	std::vector<int16> slots;
	for (const int16 slot_id : GetInventorySlots()) {
		slots.push_back(slot_id);
	}

	for (const int16 slot_id : slots) {
		EQ::ItemInstance *inst = GetInv().GetItem(slot_id);
		if (inst && inst->GetItem() && IsWeddingGift(inst->GetItem()->ID)) {
			DeleteItemInInventory(slot_id, 0, true);
		}
	}

	DeleteBucket(kGiftGivenBucket);
}

void Client::LoadMarriageState()
{
	m_spouse_charid = 0;

	if (!CharacterID()) {
		return;
	}

	// A divorce that happened while this character was elsewhere left a strip
	// marker: take the ceremony gifts away the moment they zone in. This runs
	// before the consider rule gate so the reclaim is not optional.
	if (GetBucket(kGiftStripBucket) == "1") {
		DeleteBucket(kGiftStripBucket);
		ReclaimWeddingGifts();
	}

	if (!RuleB(Custom, SpouseConsiderAlly)) {
		return;
	}

	const std::string bucket = GetBucket(kSpouseBucket);
	if (bucket.empty()) {
		return;
	}

	m_spouse_charid = Strings::ToUnsignedInt(bucket);

	// TEMP [marriage-test]: zone-in evidence while the con is being observed;
	// remove once the ceremony writer exists and the ally con is confirmed.
	LogInfo(
		"[marriage] charid [{}] spouse charid [{}]",
		CharacterID(),
		m_spouse_charid
	);
}

bool Client::IsSpouseId(uint32 charid) const
{
	return m_spouse_charid != 0 && m_spouse_charid == charid;
}

void Client::SetMarriageSpouseCharid(uint32 spouse_charid)
{
	m_spouse_charid = spouse_charid;

	if (!CharacterID()) {
		return;
	}

	DataBucketKey key = SpouseBucketKey(CharacterID());
	key.value         = std::to_string(spouse_charid);
	DataBucket::SetData(key);
}

void Client::ClearMarriageSpouse()
{
	m_spouse_charid = 0;

	if (!CharacterID()) {
		return;
	}

	DataBucket::DeleteData(SpouseBucketKey(CharacterID()));
}
