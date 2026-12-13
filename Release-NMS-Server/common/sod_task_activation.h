#pragma once

#include <string_view>
#include "database.h"
#include "rulesys.h"
#include "shared_task_admission.h"
#include "sod_progression.h"

namespace SodProgression {
// Applies to NEW requests/admissions, never an earned completion or existing
// membership reload. Both World and Zone consult fresh content definitions.
inline bool MayStartOrJoinTask(Database& content, uint32_t task, bool shared_only = false)
{
 if (task == StardouserTask) {
  if (!RuleB(SodProgression, EnableVoidGSlice) || !RuleB(TaskSystem, RecordCompletedTasks)) return false;
  auto rows = content.QueryDatabase(fmt::format(
      "SELECT COUNT(*) FROM tasks WHERE id={} AND enabled=1 AND type=1 "
      "AND BINARY title='Stardouser' AND dz_template_id={}", task, StardouserTemplate));
  return rows.Success() && rows.RowCount() == 1 &&
         SharedTaskAdmission::Number(rows.begin()[0]) == 1;
 }
 if (const auto* binding = FindVoidFTask(task)) {
  if (!RuleB(SodProgression, EnableVoidFSlice) || !RuleB(TaskSystem, RecordCompletedTasks) ||
      (shared_only && !binding->shared)) return false;
  auto result = content.QueryDatabase(fmt::format("SELECT enabled,type,title FROM tasks WHERE id={}", task));
  if (!result.Success() || result.RowCount() != 1) return false;
  auto row = result.begin();
  const auto enabled = SharedTaskAdmission::Number(row[0]);
  const auto type = SharedTaskAdmission::Number(row[1]);
  return enabled && *enabled == 1 && type && *type == (binding->shared ? 1u : 2u) &&
         row[2] && std::string_view(row[2]) == binding->title;
 }
 if (IsRatheTask(task)) {
  if (!RuleB(SodProgression, EnableRatheSlice) || !RuleB(TaskSystem, RecordCompletedTasks)) return false;
  const bool shared = IsRatheSharedTask(task);
  if (shared_only && !shared) return false;
  auto q = content.QueryDatabase(fmt::format("SELECT enabled,type FROM tasks WHERE id={}", task));
  if (!q.Success() || q.RowCount() != 1) return false;
  auto row = q.begin();
  auto enabled = SharedTaskAdmission::Number(row[0]), type = SharedTaskAdmission::Number(row[1]);
  return enabled && *enabled == 1 && type && *type == (shared ? 1u : 2u);
 }
 if (IsFieldOfScaleTask(task)) {
  if (!RuleB(SodProgression,EnableFieldOfScaleSlice) || !RuleB(TaskSystem,RecordCompletedTasks)) return false;
  const bool shared=IsFieldOfScaleSharedTask(task);
  if(shared_only && !shared)return false;
  auto q=content.QueryDatabase(fmt::format("SELECT enabled,type FROM tasks WHERE id={}",task));
  if(!q.Success() || q.RowCount()!=1)return false;
  auto row=q.begin();auto enabled=SharedTaskAdmission::Number(row[0]),type=SharedTaskAdmission::Number(row[1]);
  return enabled && *enabled==1 && type && *type==(shared?1u:2u);
 }
	if (IsKithicorTask(task)) {
		if (!RuleB(SodProgression, EnableKithicorSlice) || !RuleB(TaskSystem, RecordCompletedTasks)) return false;
		const bool shared = IsKithicorSharedTask(task);
		if (shared_only && !shared) return false;
		auto result = content.QueryDatabase(fmt::format("SELECT enabled,type FROM tasks WHERE id={}", task));
		if (!result.Success() || result.RowCount() != 1) return false;
		auto row = result.begin();
		const auto enabled = SharedTaskAdmission::Number(row[0]);
		const auto type = SharedTaskAdmission::Number(row[1]);
		return enabled && *enabled == 1 && type && *type == (shared ? 1u : 2u);
	}
	if (!IsOceangreenRequest(task)) return true;
	if((task>=920184&&task<=920189)||!RuleB(TaskSystem,RecordCompletedTasks))return false; // Outside approved first slice.
	if (!RuleB(SodProgression, EnableOceangreenSlice) || !IsReservedOceangreenTask(task)) return false;
	const bool shared = task==920178 || task==920179 || task==920180 ||
		task==920183 || task==920185 || task==920186 || task==920187;
	if (shared_only && !shared) return false;
	auto result = content.QueryDatabase(fmt::format("SELECT enabled,type FROM tasks WHERE id={}", task));
	if (!result.Success() || result.RowCount() != 1) return false;
	auto row = result.begin();
	const auto enabled = SharedTaskAdmission::Number(row[0]);
	const auto type = SharedTaskAdmission::Number(row[1]);
	return enabled && *enabled==1 && type && *type==(shared ? 1u : 2u);
}
} // namespace SodProgression
