#pragma once

#include "database.h"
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
	std::array<uint32_t, 4> prerequisites;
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

constexpr const Mission *Find(uint32_t task)
{
	for (const auto &mission : Missions) {
		if (task == mission.task) {
			return &mission;
		}
	}
	return nullptr;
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
	return task == 920139 || (task >= 920145 && task <= 920147) || task == 920154 || task == 920156;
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
inline std::optional<uint32_t> Mask(Database &db, uint32_t character)
{
	if (!character) {
		return {};
	}
	auto rows = db.QueryDatabase(fmt::format(
		"SELECT DISTINCT s.task_id FROM underfoot_tier67_attendance a "
		"JOIN completed_shared_tasks s ON s.id=a.shared_task_id AND s.task_id=a.task_id "
		"JOIN completed_shared_task_members m ON m.shared_task_id=s.id AND m.character_id=a.character_id "
		"WHERE a.character_id={} AND s.completion_time>0", character));
	if (!rows.Success()) {
		return {};
	}
	uint32_t bits = 0;
	for (auto row : rows) {
		const auto task = SharedTaskAdmission::Number(row[0]);
		if (!task) {
			return {};
		}
		for (std::size_t i = 0; i < Missions.size(); ++i) {
			if (*task == Missions[i].task) {
				bits |= 1u << i;
			}
		}
	}
	return bits;
}

} // namespace UnderfootProgression
