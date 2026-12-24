#pragma once

#include "database.h"
#include "rulesys.h"
#include "shared_task_admission.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace UnderfootProgression {

struct Mission {
	uint32_t task;
	uint32_t zone;
	uint32_t version;
	uint32_t giver;
	uint32_t spawn;
	std::array<uint32_t, 5> prerequisites;
	const char *title;
};

inline constexpr std::array<Mission, 6> Missions{{
	{920148, 480, 1, 480108, 131215, {920145, 920146, 920147, 0}, "Don't Fear the Destroyer"},
	{920165, 483, 1, 483054, 131627, {920163, 920164, 0, 0}, "Tasnise Underbelly"},
	{920157, 488, 1, 488036, 131954, {920154, 920155, 920156, 0}, "The Seeding Frenzy"},
	{920153, 486, 1, 486069, 134430, {920150, 920151, 920152, 0}, "The Search for Saunk"},
	{920136, 482, 1, 482186, 134922, {920132, 920133, 920134, 920135}, "Scent of a Woman"},
	{920140, 485, 1, 485001, 133703, {920137, 920138, 920139, 0}, "To Serve Sporali"},
}};
inline constexpr uint32_t Complete = (1u << Missions.size()) - 1;

struct Victory {
	uint32_t task;
	uint32_t zone;
	uint32_t version;
	const char *title;
};

inline constexpr std::array<Victory, 4> Tier8Victories{{
	{920162, 484, 1, "The Silent Schism"},
	{920144, 481, 1, "The Fungal Bloom"},
	{920174, 487, 1, "Bonfire of the Adherents"},
	{920170, 490, 1, "Fire in the Hole"},
}};
inline constexpr uint32_t CompleteTier8 = (1u << Tier8Victories.size()) - 1;

constexpr const Victory *FindTier8Victory(uint32_t task)
{
	for (const auto &victory : Tier8Victories) {
		if (task == victory.task) {
			return &victory;
		}
	}
	return nullptr;
}

inline constexpr uint32_t VolskasHusk = 489;
inline constexpr uint32_t Convorteum = 491;
inline constexpr uint32_t BrellsArena = 492;
inline constexpr uint32_t KillTheHatchlings = 920166;

constexpr const Mission *FindTier67(uint32_t task)
{
	for (const auto &mission : Missions) {
		if (task == mission.task) {
			return &mission;
		}
	}
	return nullptr;
}

// Fire retains its own native Gotonur acceptance and correlated request packet.
inline constexpr std::array<Mission, 3> Tier8Requests{{
	{920162, 484, 1, 484102, 150931, {920158, 920159, 920160, 920161}, "The Silent Schism"},
	{920144, 481, 1, 481071, 149976, {304129010, 304129011, 304129012, 304129013}, "The Fungal Bloom"},
	{920174, 487, 1, 487046, 150492, {920171, 920172, 920173, 0}, "Bonfire of the Adherents"},
}};

inline constexpr Mission HatchlingsRequest{
	KillTheHatchlings, VolskasHusk, 1, 489007, 136120,
	{304130001, 304130002, 304130003, 304130004, 304130005}, "Kill the Hatchlings"
};
inline constexpr Victory HatchlingsVictory{KillTheHatchlings, VolskasHusk, 1, "Kill the Hatchlings"};

inline const Mission *RequestRequiringProof(uint32_t task)
{
	if (task == KillTheHatchlings) {
		return &HatchlingsRequest;
	}
	if (RuleB(Underfoot, EnableTier9Progression)) {
		for (const auto &mission : Tier8Requests) {
			if (task == mission.task) {
				return &mission;
			}
		}
	}
	return RuleB(Underfoot, EnableTier8Progression) ? FindTier67(task) : nullptr;
}

// EQS low-population fork: missions that carry the native request/proof path
// (or Fire's own native acceptance path) and therefore accept 1-6 members.
// World uses this to bypass a stale stock min_players value on solo requests.
constexpr bool IsProofMission(uint32_t task)
{
	return FindTier67(task) != nullptr || FindTier8Victory(task) != nullptr ||
		task == KillTheHatchlings;
}

// This trailer exists only on the authenticated Zone-to-World route. The
// ordinary packet keeps its entity ID for the eventual client acknowledgement.
struct RequestProof {
	uint32_t task_id;
	uint32_t character_id;
	uint32_t entity_id;
	uint32_t npc_type_id;
	uint32_t spawn_id;
	uint32_t zone_id;
	uint32_t zone_version;
	uint32_t instance_id;
};
static_assert(sizeof(RequestProof) == 8 * sizeof(uint32_t));

constexpr bool MatchesRequest(const RequestProof &proof, const Mission &mission,
    uint32_t character, uint32_t entity)
{
	return character != 0 && entity != 0 && proof.task_id == mission.task &&
		proof.character_id == character && proof.entity_id == entity &&
		proof.npc_type_id == mission.giver && proof.spawn_id == mission.spawn &&
		proof.zone_id == mission.zone && proof.zone_version == 0 && proof.instance_id == 0;
}

constexpr bool Tier8(uint32_t zone)
{
	return zone == 481 || zone == 484 || zone == 487 || zone == 490;
}

inline bool EarnedTask(Database &db, uint32_t character, uint32_t task, bool shared)
{
	if (!character || !task) {
		return false;
	}
	auto rows = db.QueryDatabase(shared ? fmt::format(
		"SELECT EXISTS(SELECT 1 FROM completed_shared_tasks s "
		"JOIN completed_shared_task_members m ON m.shared_task_id=s.id "
		"WHERE s.task_id={} AND m.character_id={} AND s.completion_time>0)", task, character) : fmt::format(
		"SELECT EXISTS(SELECT 1 FROM completed_tasks WHERE taskid={} AND charid={} "
		"AND activityid=-1 AND completedtime>0)", task, character));
	return rows.Success() && rows.RowCount() == 1 && SharedTaskAdmission::Number(rows.begin()[0]) == 1;
}

constexpr bool SharedPrerequisite(uint32_t task)
{
	return task == 920139 || (task >= 920145 && task <= 920147) || task == 920154 || task == 920156 ||
		(task >= 920171 && task <= 920173) || task == 304129012;
}

inline bool MayRequest(Database &db, uint32_t character, const Mission &mission)
{
	for (const auto task : mission.prerequisites) {
		if (task && !EarnedTask(db, character, task, SharedPrerequisite(task))) {
			return false;
		}
	}
	return true;
}

// Gate credit uses the native archive plus the World-side physical witness
// captured atomically with it, never task offers or request prerequisites.
template <typename MissionList>
inline std::optional<uint32_t> ReadMask(
	Database &db, uint32_t character, const MissionList &missions, bool tier8)
{
	if (!character) {
		return {};
	}
	auto rows = db.QueryDatabase(fmt::format(
		"SELECT DISTINCT s.task_id FROM {} a "
		"JOIN completed_shared_tasks s ON s.id=a.shared_task_id AND s.task_id=a.task_id "
		"JOIN completed_shared_task_members m ON m.shared_task_id=s.id AND m.character_id=a.character_id "
		"WHERE a.character_id={} AND s.completion_time>0",
		tier8 ? "underfoot_tier8_attendance" : "underfoot_tier67_attendance", character));
	if (!rows.Success()) {
		return {};
	}
	uint32_t bits = 0;
	for (auto row : rows) {
		const auto task = SharedTaskAdmission::Number(row[0]);
		if (!task) {
			return {};
		}
		for (std::size_t i = 0; i < missions.size(); ++i) {
			if (*task == missions[i].task) {
				bits |= 1u << i;
			}
		}
	}
	return bits;
}

inline std::optional<uint32_t> Mask(Database &db, uint32_t character)
{
	return ReadMask(db, character, Missions, false);
}

inline std::optional<uint32_t> Tier8Mask(Database &db, uint32_t character)
{
	return ReadMask(db, character, Tier8Victories, true);
}

inline bool HasHatchlingsVictory(Database &db, uint32_t character)
{
	if (!character) {
		return false;
	}
	auto rows = db.QueryDatabase(fmt::format(
		"SELECT EXISTS(SELECT 1 FROM underfoot_hatchlings_attendance a "
		"JOIN completed_shared_tasks s ON s.id=a.shared_task_id AND s.task_id=a.task_id "
		"JOIN completed_shared_task_members m ON m.shared_task_id=s.id AND m.character_id=a.character_id "
		"WHERE a.character_id={} AND a.task_id={} AND s.completion_time>0)", character, KillTheHatchlings));
	return rows.Success() && rows.RowCount() == 1 && SharedTaskAdmission::Number(rows.begin()[0]) == 1;
}

} // namespace UnderfootProgression
