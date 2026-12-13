#pragma once

#include <array>
#include <cstdint>

namespace SodProgression {

struct VoidFTask {
	uint32_t id;
	const char* title;
	uint32_t source_zone;
	uint32_t requester;
	uint32_t destination;
	int version;
	uint32_t template_id;
	bool shared;
};

inline constexpr std::array<VoidFTask, 11> VoidFTasks{{
	{304126001, "Holding the Fort",             472, 472055,   472, 35, 921190, true},
	{304126002, "Studying the Portal",          474, 474036,   473, 35, 921191, true},
	{304126003, "Kill the Mindshear Attendants",470, 470000,     0,  0,      0, true},
	{304126004, "Kill the Corporifers",         470, 470000,     0,  0,      0, true},
	{304126005, "Free My Mind",                 470, 470000,     0,  0,      0, true},
	{304126006, "Find Telivar",                 470, 470000,     0,  0,      0, true},
	{304126007, "You Pay the Price",            470, 304126100, 0,  0,      0, false},
	{304126008, "Assist the Riftseekers",       470, 304126100, 0,  0,      0, false},
	{304126009, "Kill the Shearspawn",          470, 304126100,470, 35, 921192, true},
	{304126010, "Inside Information",           470, 304126100,470, 36, 921193, true},
	{304126011, "Meeting Adjourned!",           470, 304126100,470, 37, 921194, true}
}};

constexpr const VoidFTask* FindVoidFTask(uint32_t id)
{
	for (const auto& task : VoidFTasks) {
		if (task.id == id) return &task;
	}
	return nullptr;
}

// Kuua requests are independent. The Korafax chain starts with the stranger,
// then proceeds through Telivar's public work and three assigned instances.
constexpr bool IsVoidFPrerequisite(uint32_t prior, uint32_t task)
{
	if (task < VoidFTasks[3].id || prior < VoidFTasks[2].id) return false;
	return prior < task;
}

constexpr bool IsVoidFPublicZone(uint32_t id)
{
	return id == 472 || id == 474;
}

} // namespace SodProgression
