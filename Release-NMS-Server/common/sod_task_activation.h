#pragma once

#include <string_view>
#include "database.h"
#include "rulesys.h"
#include "shared_task_admission.h"
#include "sod_progression.h"

namespace SodProgression {
// This tree ships the original SoD group content enabled (v528 -> v532), unlike the
// upstream database these rules were designed for. A disabled group slice must leave that
// legacy task flow untouched: only slices that gate content this tree keeps dormant
// (Void F, Void G/Stardouser) may deny a request while their rule is off. This is the
// single predicate every call site uses, so a disabled slice can never suppress a live
// Oceangreen/Kithicor/Field-of-Scale/Rathe request.
inline bool RequiresActivationGate(uint32_t task)
{
	if (IsOceangreenRequest(task)) return RuleB(SodProgression, EnableOceangreenSlice);
	if (IsKithicorTask(task)) return RuleB(SodProgression, EnableKithicorSlice);
	if (IsFieldOfScaleTask(task)) return RuleB(SodProgression, EnableFieldOfScaleSlice);
	if (IsRatheTask(task)) return RuleB(SodProgression, EnableRatheSlice);
	return FindVoidFTask(task) != nullptr || task == StardouserTask;
}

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
  // Slice disabled: keep the live Rathe task flow untouched.
  if (!RuleB(SodProgression, EnableRatheSlice)) return true;
  if (!RuleB(TaskSystem, RecordCompletedTasks)) return false;
  const bool shared = IsRatheSharedTask(task);
  if (shared_only && !shared) return false;
  auto q = content.QueryDatabase(fmt::format("SELECT enabled,type FROM tasks WHERE id={}", task));
  if (!q.Success() || q.RowCount() != 1) return false;
  auto row = q.begin();
  auto enabled = SharedTaskAdmission::Number(row[0]), type = SharedTaskAdmission::Number(row[1]);
  return enabled && *enabled == 1 && type && *type == (shared ? 1u : 2u);
 }
 if (IsFieldOfScaleTask(task)) {
  // Slice disabled: keep the live v532 Field of Scale task flow untouched.
  if (!RuleB(SodProgression, EnableFieldOfScaleSlice)) return true;
  if (!RuleB(TaskSystem, RecordCompletedTasks)) return false;
  const bool shared=IsFieldOfScaleSharedTask(task);
  if(shared_only && !shared)return false;
  auto q=content.QueryDatabase(fmt::format("SELECT enabled,type FROM tasks WHERE id={}",task));
  if(!q.Success() || q.RowCount()!=1)return false;
  auto row=q.begin();auto enabled=SharedTaskAdmission::Number(row[0]),type=SharedTaskAdmission::Number(row[1]);
  return enabled && *enabled==1 && type && *type==(shared?1u:2u);
 }
	if (IsKithicorTask(task)) {
		// Slice disabled: keep the live v528 Kithicor task flow untouched.
		if (!RuleB(SodProgression, EnableKithicorSlice)) return true;
		if (!RuleB(TaskSystem, RecordCompletedTasks)) return false;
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
	// Slice disabled: keep this tree's live v528 Oceangreen task flow untouched.
	if (!RuleB(SodProgression, EnableOceangreenSlice)) return true;
	if((task>=920184&&task<=920189)||!RuleB(TaskSystem,RecordCompletedTasks))return false; // Outside approved first slice.
	if (!IsReservedOceangreenTask(task)) return false;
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
