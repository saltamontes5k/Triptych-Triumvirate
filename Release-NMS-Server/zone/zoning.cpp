/*	EQEMu: Everquest Server Emulator
	Copyright (C) 2001-2005 EQEMu Development Team (http://eqemulator.net)

	This program is free software; you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation; version 2 of the License.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY except by those people which sell it, which
	are required to give you total support for your newly bought product;
	without even the implied warranty of MERCHANTABILITY or FITNESS FOR
	A PARTICULAR PURPOSE. See the GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program; if not, write to the Free Software
	Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
*/

#include "../common/global_define.h"
#include "../common/eqemu_logsys.h"
#include "../common/rulesys.h"
#include "../common/strings.h"

#include "dynamic_zone.h"
#include "underfoot_brell_raid.h"
#include "tss_ashengate.h"
#include "queryserv.h"
#include "quest_parser_collection.h"
#include "string_ids.h"
#include "worldserver.h"
#include "zone.h"

#include "../common/underfoot_progression.h"

#include "sod_progression.h"
#include "task_shared_reward_identity.h"

#include "bot.h"

extern QueryServ* QServ;
extern WorldServer worldserver;
extern Zone* zone;

// Emerald SoD progression runtime, ported from upstream zone/zoning.cpp.
// Everything here reads this tree's own database/content connections; the
// upstream inventory-session and shared-task admission wrappers are not used.
// The raid-receipt claim methods live in client.cpp (ClaimRofRaidCurrency).
int Client::GetSodTaskCompletionState(uint32 task_id)
{
	const auto tasks = SodProgression::ReadCommittedTasks(database, content_db, CharacterID(), {task_id});
 const auto it = tasks.completion.find(task_id);
 if(SodProgression::IsFieldOfScaleTask(task_id)) {
  const auto title=tasks.titles.find(task_id);
  bool matched=false;
  for(const auto& t:SodProgression::FieldOfScaleTasks)if(t.id==task_id)matched=title!=tasks.titles.end() && title->second==t.title;
  if(!matched)return -1;
 }
 return tasks.available && it != tasks.completion.end() ? static_cast<int>(it->second) : -1;
}

SodProgression::Evidence Client::ReadSodProgression()
{
	return SodProgression::ReadEnabledGroupSlices(database, content_db, CharacterID());
}

int Client::GetUnderfootTier67Mask()
{
	if (!RuleB(Underfoot, EnableTier8Progression)) {
		return UnderfootProgression::Complete;
	}
	const auto mask = UnderfootProgression::Mask(database, CharacterID());
	return mask ? static_cast<int>(*mask) : -1;
}

int Client::GetUnderfootTier8Mask()
{
	if (!RuleB(Underfoot, EnableTier9Progression)) {
		return UnderfootProgression::CompleteTier8;
	}
	const auto mask = UnderfootProgression::Tier8Mask(database, CharacterID());
	return mask ? static_cast<int>(*mask) : -1;
}

bool Client::CanEnterUnderfootPublicZone(uint32 zone_id)
{
	if (UnderfootProgression::Tier8(zone_id)) {
		return GetUnderfootTier67Mask() == UnderfootProgression::Complete;
	}
	if (zone_id == UnderfootProgression::BrellsArena) {
		// Gilbot's Boomerang Brawl is a private shared assignment.
		return false;
	}
	if (!RuleB(Underfoot, EnableTier9Progression)) {
		return true;
	}
	if (zone_id != UnderfootProgression::VolskasHusk && zone_id != UnderfootProgression::Convorteum) {
		return true;
	}
	return GetUnderfootTier67Mask() == UnderfootProgression::Complete &&
		GetUnderfootTier8Mask() == UnderfootProgression::CompleteTier8 &&
		(zone_id != UnderfootProgression::Convorteum ||
		 UnderfootProgression::HasHatchlingsVictory(database, CharacterID()));
}

bool Client::CanRequestUnderfootMission(uint32 task_id, const NPC *giver)
{
	const auto *mission = UnderfootProgression::RequestRequiringProof(task_id);
	return mission && giver && zone && zone->GetZoneID() == mission->zone &&
		CanEnterUnderfootPublicZone(mission->zone) &&
		zone->GetInstanceID() == 0 && zone->GetInstanceVersion() == 0 &&
		giver->GetNPCTypeID() == mission->giver && giver->GetSpawnPointID() == mission->spawn &&
		UnderfootProgression::MayRequest(database, CharacterID(), *mission);
}

uint32 Client::GetSodVoidZone()
{
	const auto evidence = ReadSodProgression();
	return evidence.available ? SodProgression::VoidZone(SodProgression::ProvenVoidStage(evidence)) : 0;
}

int Client::GetSodGroupThemeState(uint32 theme)
{
	const auto evidence = ReadSodProgression();
	return evidence.available && theme < evidence.group.size() ? static_cast<int>(evidence.group[theme]) : -1;
}

int Client::GetSodJourneymanTierState(uint32 tier)
{
	return static_cast<int>(SodProgression::JourneymanTier(ReadSodProgression(), tier));
}

bool Client::CanAttendSodVoidGRaid(uint32 template_id)
{
	using namespace SodProgression;
	if (!RuleB(SodProgression, EnableVoidGSlice) || !IsVoidGRaidTemplate(template_id)) return false;
	if (template_id == TowerRaidTemplate) {
		return KeyRingCheck(TowerKey) ||
			GetInv().HasItem(TowerKey, 1, invWhereWorn | invWherePersonal | invWhereCursor) != INVALID_INDEX;
	}
	const auto evidence = ReadSodProgression();
	return evidence.available && Korafax(evidence) == Credit::Complete;
}

bool Client::CanRequestSodVoidGRaid(uint32 template_id)
{
	using namespace SodProgression;
	if (!zone || zone->GetZoneID() != DiscordZone || zone->GetInstanceVersion() != 0 ||
		zone->GetInstanceID() || !CanAttendSodVoidGRaid(template_id)) return false;
	if (template_id == KorafaxRaidTemplate) {
		// The request chain is separate from the Kuua achievements and Void F.
		const std::vector<uint32> required{304126003,304126004,304126005,304126006,
			304126007,304126009,304126010,304126011,StardouserTask};
		const auto history = ReadCommittedTasks(database, content_db, CharacterID(), required);
		if (!history.available) return false;
		for (const auto id : required) {
			if (history.completion.at(id) != Credit::Complete) return false;
		}
		return true;
	}
	auto wins = database.QueryDatabase(fmt::format(
		"SELECT COUNT(DISTINCT v.event_id) FROM sod_void_g_raid_victories v "
		"JOIN sod_void_g_raid_events e USING (dz_uuid,template_id,event_id,instance_id) "
		"WHERE v.character_id={} AND v.template_id={} AND v.event_id IN ({},{},{})", CharacterID(),
		KorafaxRaidTemplate, KorafaxRaidEvents[0], KorafaxRaidEvents[1], KorafaxRaidEvents[2]));
	return wins.Success() && wins.RowCount() == 1 &&
		SharedTaskAdmission::Number(wins.begin()[0]) == KorafaxRaidEvents.size();
}

bool Client::CanEnterSodProgressionZone(uint32 destination, int version, uint32 instance, bool preflight)
{
	if (!SodProgression::IsSodZone(destination)) return true;
	if (!SodProgression::AnyGroupSliceEnabled()) return false;
	if (SodProgression::IsVoidGRaidZone(destination, version)) {
		using namespace SodProgression;
		const auto template_id = destination == DiscordZone ? KorafaxRaidTemplate : TowerRaidTemplate;
		if ((!instance && !preflight) || !CanAttendSodVoidGRaid(template_id)) return false;
		const auto* name = destination == DiscordZone ? KorafaxRaidName : TowerRaidName;
		auto binding = content_db.QueryDatabase(fmt::format(
			"SELECT COUNT(*) FROM dynamic_zone_templates "
			"WHERE id={} AND zone_id={} AND zone_version={} AND BINARY name='{}'",
			template_id, destination, version, name));
		if (!binding.Success() || binding.RowCount() != 1 ||
			SharedTaskAdmission::Number(binding.begin()[0]) != 1) return false;
		auto row = database.QueryDatabase(fmt::format(
			"SELECT COUNT(*) FROM dynamic_zones d JOIN instance_list i ON i.id=d.instance_id "
			"JOIN dynamic_zone_members m ON m.dynamic_zone_id=d.id "
			"WHERE d.type=1 AND d.uuid<>'' AND BINARY d.name='{}' AND i.zone={} AND i.version={} AND m.character_id={} "
			"AND (i.never_expires=1 OR i.expire_at>UNIX_TIMESTAMP()) {}",
			name, destination, version, CharacterID(), instance ? fmt::format("AND i.id={}",instance) : ""));
		return row.Success() && row.RowCount() == 1 && SharedTaskAdmission::Number(row.begin()[0]) == 1;
	}
	if (instance || version>0) {
		const auto occurrence=GetSharedTaskId();
		return occurrence>0 && SodProgression::MissionEntry(database, content_db, CharacterID(),
			static_cast<uint64_t>(occurrence), destination, version, instance, preflight);
	}
	if (version<0) return false;
	if (destination==468) return RuleB(SodProgression, EnableOceangreenSlice) &&
		SodProgression::BlackburrowAccess(database, content_db, CharacterID(), IsTaskActive(920181));
	const auto evidence = ReadSodProgression();
	if (!evidence.available) return false;
	if (SodProgression::IsVoidZone(destination)) {
		return destination <= SodProgression::VoidZone(SodProgression::ProvenVoidStage(evidence));
	}
	if (RuleB(SodProgression, EnableVoidFSlice) && SodProgression::IsVoidFPublicZone(destination)) {
		return SodProgression::All(evidence.group) == SodProgression::Credit::Complete;
	}
 if (RuleB(SodProgression, EnableRatheSlice)) {
  if (destination >= 475 && destination <= 477) return true;
  // This batch binds the all-GROUP path only. Mixed group/raid evidence is
  // sufficient for Void E, never for Korafax admission. No F/G credit here.
  if (destination == 470) return SodProgression::All(evidence.group) == SodProgression::Credit::Complete;
 }
	if (RuleB(SodProgression,EnableFieldOfScaleSlice) && destination>=452 && destination<=455) return true;
	if (RuleB(SodProgression, EnableKithicorSlice) && (destination==456 || destination==457)) return true;
	return RuleB(SodProgression, EnableOceangreenSlice) &&
		SodProgression::AllowsOceangreenSliceBase(evidence, destination);
}

bool Client::CanRequestSodTask(uint32 task_id, uint32 npc_type_id)
{
	using SodProgression::Credit;
	if (task_id == SodProgression::StardouserTask) {
		if (!zone || zone->GetZoneID() != SodProgression::DiscordZone || zone->GetInstanceID() ||
			zone->GetInstanceVersion() != 0 || npc_type_id != 304126100 ||
			!SodProgression::MayStartOrJoinTask(content_db, task_id)) return false;
		const auto evidence = ReadSodProgression();
		return evidence.available && SodProgression::Korafax(evidence) == Credit::Complete &&
			GetSodTaskCompletionState(304126011) == static_cast<int>(Credit::Complete);
	}
	if (const auto* binding = SodProgression::FindVoidFTask(task_id)) {
		if (!zone || zone->GetZoneID() != binding->source_zone || zone->GetInstanceID() ||
			zone->GetInstanceVersion() != 0 || npc_type_id != binding->requester ||
			!SodProgression::MayStartOrJoinTask(content_db, task_id)) return false;
		const auto evidence = ReadSodProgression();
		if (!evidence.available || SodProgression::All(evidence.group) != Credit::Complete) return false;
		if (binding->source_zone != 470) {
			return GetModCharacterFactionLevel(1209) >= RuleI(Faction, IndifferentlyFactionMinimum);
		}
		std::vector<uint32_t> prerequisites;
		for (const auto& task : SodProgression::VoidFTasks) {
			if (SodProgression::IsVoidFPrerequisite(task.id, task_id)) prerequisites.push_back(task.id);
		}
		if (prerequisites.empty()) return true;
		const auto history = SodProgression::ReadCommittedTasks(database, content_db, CharacterID(), prerequisites);
		if (!history.available) return false;
		for (const auto id : prerequisites) {
			if (history.completion.at(id) != Credit::Complete) return false;
		}
		return true;
	}
 if (SodProgression::IsRatheTask(task_id)) {
  if (!RuleB(SodProgression, EnableRatheSlice) || !zone || zone->GetZoneID() != 476 ||
      zone->GetInstanceID() || zone->GetInstanceVersion() ||
      !SodProgression::MayStartOrJoinTask(content_db, task_id)) return false;
  uint32 giver = 0;
  std::vector<uint32> prerequisites;
  switch (task_id) {
  case 920216: giver = 476122; break;
  case 920217: giver = 476115; break;
  case 920218: giver = 476115; prerequisites = {920217}; break;
  case 920219: giver = 476115; prerequisites = {920218}; break;
  // Direct Jan2009 requester report permits these after Find Your Allies.
  // Coordinator accepted this contemporaneous interpretation for this batch.
  case 920220: case 920221: giver = 476110; prerequisites = {920217}; break;
  case 920222: giver = 476110; prerequisites = {920220,920221}; break;
  default: return false;
  }
  if (npc_type_id != giver || !entity_list.GetNPCByNPCTypeID(giver)) return false;
  if (prerequisites.empty()) return true;
  const auto history = SodProgression::ReadCommittedTasks(database, content_db, CharacterID(), prerequisites);
  if (!history.available) return false;
  for (const auto id : prerequisites) {
   const auto title = history.titles.find(id), title_end = history.titles.end();
   const auto credit = history.completion.find(id);
   if (credit == history.completion.end() || credit->second != Credit::Complete || title == title_end) return false;
   bool matched = false;
   for (const auto& task : SodProgression::RatheTasks) if (task.id == id) matched = title->second == task.title;
   if (!matched) return false;
  }
  return true;
 }
 if(SodProgression::IsFieldOfScaleTask(task_id)) {
  if(!RuleB(SodProgression,EnableFieldOfScaleSlice) || !zone || zone->GetZoneID()!=452 || zone->GetInstanceID()!=0 || zone->GetInstanceVersion()!=0 || !SodProgression::MayStartOrJoinTask(content_db,task_id))return false;
  bool giver_ok=false;std::vector<uint32_t> prerequisites;
  switch(task_id) {
  case 920197: giver_ok=(npc_type_id==452108); prerequisites={};break;
  case 920198: giver_ok=(npc_type_id==452108); prerequisites={};break;
  case 920199: giver_ok=(npc_type_id==452150); prerequisites={};break;
  case 920200: giver_ok=(npc_type_id==452079 || npc_type_id==452108 || npc_type_id==452121 || npc_type_id==452133 || npc_type_id==452147 || npc_type_id==452150); prerequisites={};break;
  case 920201: giver_ok=(npc_type_id==452079 || npc_type_id==452108 || npc_type_id==452121 || npc_type_id==452133 || npc_type_id==452147 || npc_type_id==452150); prerequisites={};break;
  case 920202: giver_ok=(npc_type_id==452079 || npc_type_id==452108 || npc_type_id==452121 || npc_type_id==452133 || npc_type_id==452147 || npc_type_id==452150); prerequisites={};break;
  case 920203: giver_ok=(npc_type_id==452079 || npc_type_id==452108 || npc_type_id==452121 || npc_type_id==452133 || npc_type_id==452147 || npc_type_id==452150); prerequisites={};break;
  case 920204: giver_ok=(npc_type_id==452079); prerequisites={};break;
  case 920205: giver_ok=(npc_type_id==452150); prerequisites={};break;
  case 920206: giver_ok=(npc_type_id==452150); prerequisites={};break;
  case 920207: giver_ok=(npc_type_id==452150); prerequisites={};break;
  case 920208: giver_ok=(npc_type_id==452150); prerequisites={};break;
  case 920209: giver_ok=(npc_type_id==452147); prerequisites={};break;
  case 920210: giver_ok=(npc_type_id==452147); prerequisites={920209};break;
  case 920211: giver_ok=(npc_type_id==452147); prerequisites={920209,920210};break;
  case 920212: giver_ok=(npc_type_id==452147); prerequisites={920209,920210,920211};break;
  case 920213: giver_ok=(npc_type_id==452147); prerequisites={920209,920210,920211,920212};break;
  case 920214: giver_ok=(npc_type_id==452147); prerequisites={920209,920210,920211,920212,920213};break;
  case 920215: giver_ok=(npc_type_id==452147); prerequisites={920209,920210,920211,920212,920213,920214};break;
  default:return false;
  }
  if(!giver_ok || !entity_list.GetNPCByNPCTypeID(npc_type_id))return false;
  if((task_id==920205 || task_id==920206 || task_id==920207 || task_id==920208) && !IsTaskActive(920199))return false;
  if(task_id>=920209 && task_id<=920215) {
   std::vector<uint32_t> ids;
   for(const auto& t:SodProgression::FieldOfScaleTasks)ids.push_back(t.id);
   const auto h=SodProgression::ReadCommittedTasks(database,content_db,CharacterID(),ids);
   if(!h.available)return false;
   for(const auto& t:SodProgression::FieldOfScaleTasks) {
    const auto title=h.titles.find(t.id);const auto credit=h.completion.find(t.id);
    if(title==h.titles.end() || title->second!=t.title || credit==h.completion.end())return false;
   }
   std::array<Credit,8> completed{};unsigned index=0;
   for(const auto& t:SodProgression::FieldOfScaleAudienceTasks)completed[index++]=h.completion.at(t.id);
   if(!SodProgression::FieldOfScaleAudienceReady(completed))return false;
   for(const auto id:prerequisites)if(h.completion.at(id)!=Credit::Complete)return false;
   if(task_id>=920211) {
    bool all_group=true;
    for(const auto& t:SodProgression::FieldOfScaleGroupTasks)
     if(h.completion.at(t.id)!=Credit::Complete)all_group=false;
    if(h.completion.at(task_id)==Credit::Complete && !all_group)return false;
   }
   return true;
  }
  if(prerequisites.empty())return true;
  const auto h=SodProgression::ReadCommittedTasks(database,content_db,CharacterID(),prerequisites);
  if(!h.available)return false;
  for(const auto id:prerequisites) {
   const auto credit=h.completion.find(id),dummy=h.completion.end();
   if(credit==dummy || credit->second!=Credit::Complete)return false;
   const auto title=h.titles.find(id);
   bool matched=false;
   for(const auto& t:SodProgression::FieldOfScaleTasks)if(t.id==id)matched=title!=h.titles.end() && title->second==t.title;
   if(!matched)return false;
  }
  return true;
 }
	if (SodProgression::IsKithicorTask(task_id)) {
		if (!RuleB(SodProgression, EnableKithicorSlice) || !zone || zone->GetZoneID()!=456 ||
			zone->GetInstanceID()!=0 || zone->GetInstanceVersion()!=0 ||
			!SodProgression::MayStartOrJoinTask(content_db, task_id)) return false;
		uint32 giver = 0;
		std::vector<uint32_t> prerequisites;
		switch (task_id) {
		case 920191: giver=456178; break;
		case 920192: giver=456174; prerequisites={920194,920195}; break;
		case 920193: giver=456171; prerequisites={920194,920195}; break;
		case 920194: giver=456172; break;
		case 920195: giver=456171; prerequisites={920194}; break;
		case 920196: giver=456175; break;
		default: return false;
		}
		if (npc_type_id!=giver) return false;
		auto* npc=entity_list.GetNPCByNPCTypeID(giver);
		if (!npc) return false;
		// Native faction includes EQUIPPED item modifiers. Vengeance's Kindly
		// threshold has period corroboration; no inventory-possession shortcut.
		const auto faction=GetFactionLevel(CharacterID(),giver,GetFactionRace(),GetClass(),GetDeity(),npc->GetPrimaryFaction(),npc);
		if (faction > (task_id==920195 ? FACTION_KINDLY : FACTION_AMIABLY)) return false;
		if (prerequisites.empty()) return true;
		const auto history=SodProgression::ReadCommittedTasks(database,content_db,CharacterID(),prerequisites);
		if (!history.available) return false;
		for (const auto prerequisite:prerequisites) {
			const auto it=history.completion.find(prerequisite);
			if (it==history.completion.end() || it->second!=Credit::Complete) return false;
		}
		return true;
	}
	if (!SodProgression::IsOceangreenRequest(task_id)) return true;
	if (!RuleB(SodProgression, EnableOceangreenSlice) || !zone) return false;
	if (!SodProgression::MayStartOrJoinTask(content_db, task_id)) return false;
	uint32 giver = 0;
	uint32 giver_zone = 466;
	std::vector<uint32_t> prerequisites;
	switch (task_id) {
	case 920175: giver = 466141; prerequisites = {920175,920176}; break;
	case 920176: giver = 466141; prerequisites = {920175}; break;
	case 920177: giver = 466035; prerequisites = {920175,920176}; break;
	case 920178: giver = 466035; prerequisites = {920177}; break;
	case 920179: giver = 466035; prerequisites = {920178}; break;
	case 920180: giver = 466160; prerequisites = {920183}; break;
	case 920181: giver = 466154; break;
	case 920182: giver = 466157; break;
	case 920183: giver = 466160; prerequisites = {920181,920190,920182}; break;
	case 920184: giver = 467066; giver_zone = 467; break;
	case 920185: giver = 467066; giver_zone = 467; prerequisites = {920184}; break;
	case 920186: giver = 467066; giver_zone = 467; prerequisites = {920185}; break;
	case 920187: giver = 467069; giver_zone = 467; prerequisites = {920184,920185,920186}; break;
	case 920190: giver = 466155; break;
	default: return false; // requester/raid contracts not yet bound by this packet
	}
	if (npc_type_id != giver || zone->GetZoneID() != giver_zone) return false;
	if (prerequisites.empty()) return true;
	const auto tasks = SodProgression::ReadCommittedTasks(database, content_db, CharacterID(), prerequisites);
	if (!tasks.available) return false;
	if (task_id == 920175) {
		// Both Sergeant tasks become repeatable after the second is complete.
		return tasks.completion.at(920175) == Credit::Incomplete ||
			(tasks.completion.at(920175) == Credit::Complete && tasks.completion.at(920176) == Credit::Complete);
	}
	for (const auto prerequisite : prerequisites) {
		const auto it = tasks.completion.find(prerequisite);
		if (it == tasks.completion.end() || it->second != Credit::Complete) return false;
	}
	return true;
}

#include "../common/repositories/character_peqzone_flags_repository.h"
#include "../common/repositories/zone_flags_repository.h"
#include "../common/events/player_event_logs.h"


void Client::Handle_OP_ZoneChange(const EQApplicationPacket *app) {
	const auto dreadspire_door = m_dreadspire_door_pending;
	m_dreadspire_door_pending = DreadspireDoorAdmission::None;
	if (RuleB(Bots, Enabled)) {
		Bot::ProcessClientZoneChange(this);
	}

	bZoning = true;
	if (app->size != sizeof(ZoneChange_Struct)) {
		LogDebug("Wrong size: OP_ZoneChange, size=[{}], expected [{}]", app->size, sizeof(ZoneChange_Struct));
		return;
	}

#if EQDEBUG >= 5
	LogDebug("Zone request from [{}]", GetName());
	DumpPacket(app);
#endif
	auto* zc = (ZoneChange_Struct*)app->pBuffer;

	LogZoning(
		"Client [{}] char_name [{}] zoning to [{}] ({}) instance_id [{}] x [{}] y [{}] z [{}] zone_reason [{}] success [{}] zone_mode [{}] ({})",
		GetCleanName(),
		zc->char_name,
		ZoneName(zc->zoneID) ? ZoneName(zc->zoneID) : "Unknown",
		zc->zoneID,
		zc->instanceID,
		zc->x,
		zc->y,
		zc->z,
		zc->zone_reason,
		zc->success,
		GetZoneModeString(zone_mode),
		int(zone_mode)
	);

	// NMS: a shroud form change forces a client reconnect by sending a decoy
	// zone id (1, or 2 when already in zone 1) while ZonePC parks the real
	// destination in zonesummon_id / zonesummon_instance_id. RoF2 does not
	// reliably echo that instance id back in OP_ZoneChange: without this the
	// reload lands in the public version of the mission zone (or the decoy
	// itself), global_player.pl strips the form on zone-in, and every McKenzie
	// controller then fails the mission for having no members.
	if (zone_mode == EvacToSafeCoords && zonesummon_id) {
		if (zc->zoneID != zonesummon_id || zc->instanceID != zonesummon_instance_id) {
			LogZoning(
				"Client [{}] decoy reconnect resolved to zone [{}] instance [{}] (client reported zone [{}] instance [{}])",
				GetCleanName(), zonesummon_id, zonesummon_instance_id, zc->zoneID, zc->instanceID);
		}
		zc->zoneID     = zonesummon_id;
		zc->instanceID = static_cast<uint16>(zonesummon_instance_id);
	}

	uint16 target_zone_id = 0;
	auto target_instance_id = zc->instanceID;
	ZonePoint* zone_point = nullptr;

	//figure out where they are going.
	if (zc->zoneID == 0) {
		//client dosent know where they are going...
		//try to figure it out for them.

		switch(zone_mode) {
			case EvacToSafeCoords:
			case ZoneToSafeCoords:
				//going to safe coords, but client dosent know where?
				//assume it is this zone for now.
				target_zone_id = zone->GetZoneID();
				break;
			case GMSummon:
			case GMHiddenSummon:
			case ZoneSolicited: //we told the client to zone somewhere, so we know where they are going.
				target_zone_id = zonesummon_id;
				break;
			case GateToBindPoint:
			case ZoneToBindPoint:
				target_zone_id = m_pp.binds[0].zone_id;
				target_instance_id = m_pp.binds[0].instance_id;
				break;
			case ZoneUnsolicited: //client came up with this on its own.
				zone_point = zone->GetClosestZonePointWithoutZone(GetX(), GetY(), GetZ(), this, ZONEPOINT_NOZONE_RANGE);
				if (zone_point) {
					//we found a zone point, which is a reasonable distance away
					//assume that is the one were going with.
					target_zone_id = zone_point->target_zone_id;
					target_instance_id = zone_point->target_zone_instance;
				} else {
					//unable to find a zone point... is there anything else
					//that can be a valid un-zolicited zone request?

					Message(Chat::Red, "Invalid unsolicited zone request.");
					LogError("Zoning [{}]: Invalid unsolicited zone request to zone id [{}]", GetName(), target_zone_id);
					cheat_manager.CheatDetected(GetBindZoneID() == target_zone_id ? MQGate : MQZone, glm::vec3(zc->x, zc->y, zc->z));
					SendZoneCancel(zc);
					return;
				}
				break;
			default:
				break;
		};
	} else {
		// This is to allow both 6.2 and Titanium clients to perform a proper zoning of the client when evac/succor
		// WildcardX 27 January 2008
		if (zone_mode == EvacToSafeCoords && zonesummon_id) {
			target_zone_id = zonesummon_id;
		} else {
			target_zone_id = zc->zoneID;
		}

		//if we are zoning to a specific zone unsolicied,
		//then until otherwise determined, they must be zoning
		//on a zone line.
		if (zone_mode == ZoneUnsolicited) {
			if (target_zone_id == zone->GetZoneID()) {
				SendZoneCancel(zc);
				return;
			}

			zone_point = zone->GetClosestZonePoint(glm::vec3(GetPosition()), target_zone_id, this, ZONEPOINT_ZONE_RANGE);
			//if we didnt get a zone point, or its to a different zone,
			//then we assume this is invalid.
			if (!zone_point || zone_point->target_zone_id != target_zone_id) {
				LogError("Zoning [{}]: Invalid unsolicited zone request to zone id [{}]", GetName(), target_zone_id);
				cheat_manager.CheatDetected(GetBindZoneID() == target_zone_id ? MQGate : MQZone, glm::vec3(zc->x, zc->y, zc->z));
				SendZoneCancel(zc);
				return;
			}
		}
	}

	// level-based zone routing + static-global instance attach (world content middleware);
	// applied to the resolved target so zone point validation above sees the raw request
	bool redirected_zone = false;
	{
		uint32 routed_zone_id     = target_zone_id;
		uint32 routed_instance_id = target_instance_id;
		if (WorldContentService::Instance()->ResolveZoneRouting(routed_zone_id, routed_instance_id, GetLevel())) {
			redirected_zone    = routed_zone_id != target_zone_id;
			target_zone_id     = static_cast<uint16>(routed_zone_id);
			target_instance_id = routed_instance_id;
		}
	}

	// The original Kurn walk-through trigger reaches this native zone-point
	// path before the remote click door. Select only the active owned mission;
	// retain the original point and its target geometry for the transfer below.
	if (RuleB(SodProgression, EnableFieldOfScaleSlice) && zone_mode == ZoneUnsolicited && zone_point &&
		zone->GetZoneID() == 452 && zone->GetInstanceID() == 0 && zone->GetInstanceVersion() == 0 &&
		(zone_point->number == 200 || zone_point->number == 210) &&
		zone_point->target_zone_id == 455 && zone_point->target_zone_instance == 0 &&
		target_zone_id == 455 && target_instance_id == 0 && GetTaskState()) {
		const auto& active = GetTaskState()->GetActiveSharedTask();
		if (active.task_id == 920211 || active.task_id == 920214) {
			const auto run = TaskSharedRewardIdentity::ReadRun(database, CharacterID(), active.task_id);
			if (!run || GetSharedTaskId() <= 0 || run->id != static_cast<uint64_t>(GetSharedTaskId()) ||
				active.accepted_time <= 0 || run->accepted_time != static_cast<uint32_t>(active.accepted_time)) {
				SendZoneCancel(zc);
				return;
			}
			const int version = active.task_id == 920214 ? 2 : 1;
			uint32 matched = 0;
			for (auto* owned : GetDynamicZones(455, version)) {
				if (!owned || owned->GetType() != DynamicZoneType::Mission || !owned->IsValid() ||
					owned->IsExpired() || !owned->HasZoneInLocation()) continue;
				if (!SodProgression::MissionEntry(database, content_db, CharacterID(), run->id,
					455, version, owned->GetInstanceID(), false)) continue;
				if (matched) { SendZoneCancel(zc); return; }
				matched = owned->GetInstanceID();
			}
			if (!matched) { SendZoneCancel(zc); return; }
			target_instance_id = matched;
		}
	}

	// Only the verified original Hills -> Blackburrow zone point selects an
	// admitted mission. Explicit/GM/bind/internal moves keep their destination.
	if(SodProgression::AnyGroupSliceEnabled()&&zone_mode==ZoneUnsolicited&&zone_point&&
	 zone->GetZoneID()==466&&zone->GetInstanceID()==0&&zone_point->number==30&&
	 zone_point->target_zone_id==468&&zone_point->target_zone_instance==0&&target_zone_id==468&&target_instance_id==0&&GetTaskState()) {
		const auto task=GetTaskState()->GetActiveSharedTask().task_id;
		if(task==920180||task==920183) {
			const int version=task==920183?1:2;uint32 matched=0;
			for(auto* dz:GetDynamicZones(468,version)) {
				if(!dz||dz->GetType()!=DynamicZoneType::Mission||!dz->IsValid()||dz->IsExpired()||!dz->HasZoneInLocation())continue;
				if(!SodProgression::MissionEntry(database,content_db,CharacterID(),GetSharedTaskId(),468,version,dz->GetInstanceID(),false))continue;
				if(matched){SendZoneCancel(zc);return;}matched=dz->GetInstanceID();
			}
			if(!matched){SendZoneCancel(zc);return;}target_instance_id=matched;
		}
	}

	if (target_instance_id) {
		LogZoning(
			"Client [{}] attempting zone to instance_id [{}] zone [{}] ({})",
			GetCleanName(),
			target_instance_id,
			ZoneName(target_zone_id) ? ZoneName(target_zone_id) : "Unknown",
			target_zone_id
		);

		//make sure we are in it and it's unexpired.
		if (!database.VerifyInstanceAlive(target_instance_id, CharacterID())) {
			Message(
				Chat::Red,
				fmt::format(
					"Instance ID {} was expired or you were not a member of it.",
					target_instance_id
				).c_str()
			);
			LogZoning("Client [{}] Invalid zone instance request to zone id [{}]", GetCleanName(), target_zone_id);
			SendZoneCancel(zc);
			return;
		}

		if (!database.VerifyZoneInstance(target_zone_id, target_instance_id)) {
			Message(
				Chat::Red,
				fmt::format(
					"Instance ID was {}, this does not match Zone ID {}.",
					target_instance_id,
					target_zone_id
				).c_str()
			);
			LogZoning("Client [{}] Invalid zone instance request to zone id [{}]", GetCleanName(), target_zone_id);
			SendZoneCancel(zc);
			return;
		}
	}

	// Only redirect a verified default return from outside the Void. Never
	// rewrite internal Void self-zone points, explicit variants or instances.
	if (SodProgression::AnyGroupSliceEnabled() && !GetGM() &&
		zone_mode == ZoneUnsolicited && zone_point &&
		SodProgression::IsDefaultVoidReturnPoint(zone->GetZoneID(), zone_point->number) &&
		zone_point->target_zone_id == 459 && zone_point->target_zone_instance == 0 &&
		target_zone_id == 459 && target_instance_id == 0) {
		const auto resolved = GetSodVoidZone();
		if (!resolved) { SendZoneCancel(zc); return; }
		target_zone_id = resolved;
	}

	/* Check for Valid Zone */
	auto* target_zone_name = ZoneName(target_zone_id);
	if (!target_zone_name) {
		//invalid zone...
		Message(Chat::Red, "Invalid target zone ID.");
		LogError("Zoning [{}]: Unable to get zone name for zone id [{}]", GetName(), target_zone_id);
		SendZoneCancel(zc);
		return;
	}

	auto target_instance_version = database.GetInstanceVersion(target_instance_id);
	auto zone_data = GetZoneVersionWithFallback(
		ZoneID(target_zone_name),
		target_instance_version
	);
	if (!zone_data) {
		Message(Chat::Red, "Invalid target zone while getting safe points.");
		LogError("Zoning [{}]: Unable to get safe coordinates for zone [{}]", GetName(), target_zone_name);
		SendZoneCancel(zc);
		return;
	}

	float safe_x, safe_y, safe_z, safe_heading;
	int16 min_status = AccountStatus::Player;
	uint8 min_level  = 0;

	LogZoning("Loaded zone flag [{}]", zone_data->flag_needed);

	safe_x       = zone_data->safe_x;
	safe_y       = zone_data->safe_y;
	safe_z       = zone_data->safe_z;
	safe_heading = zone_data->safe_heading;
	min_status   = zone_data->min_status;
	min_level    = zone_data->min_level;

	if (parse->PlayerHasQuestSub(EVENT_ZONE)) {
		const auto& export_string = fmt::format(
			"{} {} {} {} {} {}",
			zone->GetZoneID(),
			zone->GetInstanceID(),
			zone->GetInstanceVersion(),
			target_zone_id,
			target_instance_id,
			target_instance_version
		);

		auto val = parse->EventPlayer(EVENT_ZONE, this, export_string, 0);
		if (val != 0) {
			if (val > 0) {
				target_zone_id = val;

			} else {
				SendZoneCancel(zc);
				return;
			}
		}
	}

	if (PlayerEventLogs::Instance()->IsEventEnabled(PlayerEvent::ZONING)) {
		auto e = PlayerEvent::ZoningEvent{};
		e.from_zone_long_name   = zone->GetLongName();
		e.from_zone_short_name  = zone->GetShortName();
		e.from_zone_id          = zone->GetZoneID();
		e.from_instance_id      = zone->GetInstanceID();
		e.from_instance_version = zone->GetInstanceVersion();
		e.to_zone_long_name     = ZoneLongName(target_zone_id);
		e.to_zone_short_name    = ZoneName(target_zone_id);
		e.to_zone_id            = target_zone_id;
		e.to_instance_id        = target_instance_id;
		e.to_instance_version   = target_instance_version;

		RecordPlayerEventLog(PlayerEvent::ZONING, e);
	}

	//handle circumvention of zone restrictions
	//we need the value when creating the outgoing packet as well.
	uint8 ignore_restrictions = zonesummon_ignorerestrictions;
	zonesummon_ignorerestrictions = 0;

	auto target_x = 0.0f, target_y = 0.0f, target_z = 0.0f, target_heading = 0.0f;
	switch (zone_mode) {
		case EvacToSafeCoords:
		case ZoneToSafeCoords:
			LogDebug(
				"Zoning [{}] to safe coords ([{}], [{}], [{}], [{}]) in [{}] ([{}])",
				GetName(),
				safe_x,
				safe_y,
				safe_z,
				safe_heading,
				target_zone_name,
				target_zone_id
			);
			target_x = safe_x;
			target_y = safe_y;
			target_z = safe_z;
			target_heading = safe_heading;
			break;
		case GMSummon:
		case GMHiddenSummon:
			target_x = m_ZoneSummonLocation.x;
			target_y = m_ZoneSummonLocation.y;
			target_z = m_ZoneSummonLocation.z;
			target_heading = m_ZoneSummonLocation.w;
			ignore_restrictions = 1;
			break;
		case GateToBindPoint:
			target_x = m_pp.binds[0].x;
			target_y = m_pp.binds[0].y;
			target_z = m_pp.binds[0].z;
			target_heading = m_pp.binds[0].heading;
			break;
		case ZoneToBindPoint:
			target_x = m_pp.binds[0].x;
			target_y = m_pp.binds[0].y;
			target_z = m_pp.binds[0].z;
			target_heading = m_pp.binds[0].heading;
			ignore_restrictions = 1;	//can always get to our bind point? seems exploitable
			break;
		case ZoneSolicited: //we told the client to zone somewhere, so we know where they are going.
			//recycle zonesummon variables
			target_x = m_ZoneSummonLocation.x;
			target_y = m_ZoneSummonLocation.y;
			target_z = m_ZoneSummonLocation.z;
			target_heading = m_ZoneSummonLocation.w;
			break;
		case ZoneUnsolicited: //client came up with this on its own.
			//client requested a zoning... what are the cases when this could happen?

			//Handle zone point case:
			if (zone_point) {
				//they are zoning using a valid zone point, figure out coords

				//999999 is a placeholder for 'same as where they were from'
				target_x = zone_point->target_x == 999999 ? GetX() : zone_point->target_x;
				target_y = zone_point->target_y == 999999 ? GetY() : zone_point->target_y;
				target_z = zone_point->target_z == 999999 ? GetZ() : zone_point->target_z;
				target_heading = zone_point->target_heading == 999 ? GetHeading() : zone_point->target_heading;
				break;
			}

			//for now, there are no other cases...

			//could not find a valid reason for them to be zoning, stop it.
			cheat_manager.CheatDetected(GetBindZoneID() == target_zone_id ? MQGate : MQZone, glm::vec3(zc->x, zc->y, zc->z));

			LogError("Zoning [{}]: Invalid unsolicited zone request to zone id [{}]. Not near a zone point", GetName(), target_zone_name);
			SendZoneCancel(zc);
			return;
		default:
			break;
	};

	// level routing redirected us to a replacement zone with its own coordinate space
	// (e.g. nro -> northro): arrival coords from zone points/binds/ports are meaningless
	// there, so land on the target zone's safe point instead (GM summons keep their coords)
	if (redirected_zone && zone_mode != GMSummon && zone_mode != GMHiddenSummon) {
		target_x       = safe_x;
		target_y       = safe_y;
		target_z       = safe_z;
		target_heading = safe_heading;
	}

	auto zoning_message = ZoningMessage::ZoneSuccess;

	// Public Dreadspire accepts an ordinary transfer from an authenticated entrance door.
	const bool entering_public_dreadspire = target_zone_id == 351 && target_instance_id == 0 &&
		target_instance_version == 0 && (zone->GetZoneID() != 351 || zone->GetInstanceID() != 0);
	const bool used_dreadspire_door = zone_mode == ZoneSolicited && zonesummon_id == 351 &&
		IsDreadspireDoorOrigin(dreadspire_door);
	if (entering_public_dreadspire && !used_dreadspire_door &&
		Admin() < AccountStatus::QuestTroupe && zone_mode != GMSummon && zone_mode != GMHiddenSummon) {
		zoning_message = ZoningMessage::ZoneNoExperience;
	}

	// Ordinary scripted ignore_restrictions is not progression proof. Native
	// GM-directed summons retain their administrative override for any target.
	if (SodProgression::AnyGroupSliceEnabled() && !GetGM() &&
		zone_mode != GMSummon && zone_mode != GMHiddenSummon &&
		SodProgression::IsSodZone(target_zone_id) && !CanEnterSodProgressionZone(target_zone_id, target_instance_version, target_instance_id, false)) {
		zoning_message = ZoningMessage::ZoneNoExperience;
	}

	// Underfoot public-zone access: Tier 8 zones require all six earned Tier 6/7
	// group missions; the earned Tier 9 zones and the private Arena assignment are
	// governed by CanEnterUnderfootPublicZone as well. Inert while the rules are off.
	if (!GetGM() && zone_mode != GMSummon && zone_mode != GMHiddenSummon &&
		target_instance_id == 0 && target_instance_version == 0 &&
		!CanEnterUnderfootPublicZone(target_zone_id)) {
		zoning_message = ZoningMessage::ZoneNoExperience;
	}

	if (!GetGM() && UnderfootBrellRaid::KeyedRaid(target_zone_id, target_instance_version) &&
		!CanEnterUnderfootBrellRaid(target_zone_id, target_instance_id, target_instance_version)) {
		zoning_message = ZoningMessage::ZoneNoExperience;
	}

	// Check Minimum Status, Minimum Level, Maximum Level, and Zone Flag
	if (
		!ignore_restrictions &&
		!CanEnterZone(ZoneName(target_zone_id), target_instance_version)
	) {
		zoning_message = ZoningMessage::ZoneNoExperience;
	}

	//TODO: ADVENTURE ENTRANCE CHECK

	// Expansion checks and routing
	if (WorldContentService::Instance()->GetCurrentExpansion() >= Expansion::Classic && !GetGM()) {
		bool meets_zone_expansion_check = false;

		auto z = ZoneStore::Instance()->GetZoneWithFallback(ZoneID(target_zone_name), 0);
		if (z->expansion <= WorldContentService::Instance()->GetCurrentExpansion() || z->bypass_expansion_check) {
			meets_zone_expansion_check = true;
		}

		LogZoning(
			"Checking zone request [{}] for expansion [{}] ({}) success [{}]",
			target_zone_name,
			(WorldContentService::Instance()->GetCurrentExpansion()),
			WorldContentService::Instance()->GetCurrentExpansionName(),
			meets_zone_expansion_check ? "true" : "false"
		);

		if (!meets_zone_expansion_check) {
			zoning_message = ZoningMessage::ZoneNoExpansion;
		}
	}

	if (WorldContentService::Instance()->GetCurrentExpansion() >= Expansion::Classic && GetGM()) {
		LogInfo("[{}] Bypassing zone expansion checks because GM flag is set", GetCleanName());
		Message(Chat::White, "Your GM flag allows you to bypass zone expansion checks.");
	}

	if (zoning_message == ZoningMessage::ZoneSuccess) {
		DoZoneSuccess(zc, target_zone_id, target_instance_id, target_x, target_y, target_z, target_heading, ignore_restrictions);
	} else {
		LogDebug("Zoning [{}]: Rules prevent this char from zoning into [{}]", GetName(), target_zone_name);
		SendZoneError(zc, zoning_message);
	}
}

void Client::RestoreRejectedZonePosition() {
	// DoZoneSuccess saves the destination before world accepts the transfer.
	// On rejection both the live position and durable profile must return to
	// this zone; resetting only zone/instance leaves destination coordinates.
	m_Position = m_zone_transfer_origin_valid ? m_zone_transfer_origin :
		glm::vec4(m_RewindLocation.x, m_RewindLocation.y, m_RewindLocation.z, m_Position.w);
	m_zone_transfer_origin_valid = false;
	SetZone(zone->GetZoneID(), zone->GetInstanceID());
	m_pp.zone_id = zone->GetZoneID();
	m_pp.zoneInstance = zone->GetInstanceID();
	m_pp.x = m_Position.x;
	m_pp.y = m_Position.y;
	m_pp.z = m_Position.z;
	m_pp.heading = m_Position.w;
	bZoning = false;
	m_lock_save_position = false;
	zone_mode = ZoneUnsolicited;
	m_ZoneSummonLocation = glm::vec4();
	zonesummon_id = 0;
	zonesummon_ignorerestrictions = 0;
	SaveCharacterData();
}

void Client::SendZoneCancel(ZoneChange_Struct *zc) {
	//effectively zone them right back to where they were
	//unless we find a better way to stop the zoning process.
	cheat_manager.SetExemptStatus(Port, true);
	EQApplicationPacket *outapp = nullptr;
	outapp = new EQApplicationPacket(OP_ZoneChange, sizeof(ZoneChange_Struct));
	ZoneChange_Struct *zc2 = (ZoneChange_Struct*)outapp->pBuffer;

	LogZoning(
		"(zs) Client [{}] char_name [{}] zoning to [{}] ({}) cancelled instance_id [{}] x [{}] y [{}] z [{}] zone_reason [{}] success [{}]",
		GetCleanName(),
		zc->char_name,
		ZoneName(zc2->zoneID) ? ZoneName(zc2->zoneID) : "Unknown",
		zc->zoneID,
		zc->instanceID,
		zc->x,
		zc->y,
		zc->z,
		zc->zone_reason,
		zc->success
	);

	strn0cpy(zc2->char_name, zc->char_name, 64);
	zc2->zoneID = zone->GetZoneID();
	zc2->success = 1;
	zc2->instanceID = zone->GetInstanceID();

	// Unsolicited zone lines still use rewind to avoid a zone-line loop;
	// solicited transfers use their captured source position.
	RestoreRejectedZonePosition();
	zc2->x       = m_Position.x;
	zc2->y       = m_Position.y;
	zc2->z       = m_Position.z;

	LogZoning(
		"(zc2) Client [{}] char_name [{}] zoning to [{}] ({}) cancelled instance_id [{}] x [{}] y [{}] z [{}] zone_reason [{}] success [{}]",
		GetCleanName(),
		zc2->char_name,
		ZoneName(zc2->zoneID) ? ZoneName(zc2->zoneID) : "Unknown",
		zc2->zoneID,
		zc2->instanceID,
		zc2->x,
		zc2->y,
		zc2->z,
		zc2->zone_reason,
		zc2->success
	);

	outapp->priority = 6;
	FastQueuePacket(&outapp);

	//reset to unsolicited.
	zone_mode = ZoneUnsolicited;
	zonesummon_id = 0;
	zonesummon_instance_id = 0;
	// reset since we're not zoning anymore
	bZoning = false;
	// remove save position lock
	m_lock_save_position = false;
}

void Client::SendZoneError(ZoneChange_Struct *zc, int8 err)
{
	RestoreRejectedZonePosition();
	LogDebug("Zone [{}] is not available because target wasn't found or character insufficent level", zc->zoneID);
	cheat_manager.SetExemptStatus(Port, true);
	EQApplicationPacket *outapp = nullptr;
	outapp = new EQApplicationPacket(OP_ZoneChange, sizeof(ZoneChange_Struct));
	ZoneChange_Struct *zc2 = (ZoneChange_Struct*)outapp->pBuffer;
	strcpy(zc2->char_name, zc->char_name);
	zc2->zoneID = zc->zoneID;
	zc2->success = err;
	outapp->priority = 6;
	FastQueuePacket(&outapp);

	LogZoning(
		"Client [{}] char_name [{}] zoning to [{}] ({}) (error) instance_id [{}] x [{}] y [{}] z [{}] zone_reason [{}] success [{}]",
		GetCleanName(),
		zc2->char_name,
		ZoneName(zc2->zoneID) ? ZoneName(zc2->zoneID) : "Unknown",
		zc2->zoneID,
		zc2->instanceID,
		zc2->x,
		zc2->y,
		zc2->z,
		zc2->zone_reason,
		zc2->success
	);

	//reset to unsolicited.
	zone_mode = ZoneUnsolicited;
	zonesummon_id = 0;
	zonesummon_instance_id = 0;
	// reset since we're not zoning anymore
	bZoning = false;
	// remove save position lock
	m_lock_save_position = false;
}

void Client::DoZoneSuccess(ZoneChange_Struct *zc, uint16 zone_id, uint32 instance_id, float dest_x, float dest_y, float dest_z, float dest_h, int8 ignore_r) {
	//this is called once the client is fully allowed to zone here
	//it takes care of all the activities which occur when a client zones out

	if (!m_zone_transfer_origin_valid) {
		m_zone_transfer_origin = m_Position;
		m_zone_transfer_origin_valid = true;
	}
	SendLogoutPackets();

	/* Dont clear aggro until the zone is successful */
	entity_list.RemoveFromHateLists(this);

	if(GetPet())
		entity_list.RemoveFromHateLists(GetPet());

	if (GetPendingDzInviteID() != 0)
	{
		// live re-invites if client zoned with a pending invite, save pending invite info in world
		if (auto dz = DynamicZone::FindDynamicZoneByID(GetPendingDzInviteID(), DynamicZoneType::Expedition))
		{
			dz->SendWorldPendingInvite(m_dz_invite, GetName());
		}
	}

	LogZoning(
		"Client [{}] char_name [{}] zoning to [{}] ({}) instance_id [{}] x [{}] y [{}] z [{}] zone_reason [{}] success [{}]",
		GetCleanName(),
		zc->char_name,
		ZoneName(zone_id) ? ZoneName(zone_id) : "Unknown",
		zone_id,
		instance_id,
		dest_x,
		dest_y,
		dest_z,
		zc->zone_reason,
		zc->success
	);

	//set the player's coordinates in the new zone so they have them
	//when they zone into it
	m_Position.x = dest_x; //these coordinates will now be saved when ~client is called
	m_Position.y = dest_y;
	m_Position.z = dest_z;
	m_Position.w = dest_h; // Cripp: fix for zone heading
	m_pp.heading = dest_h;
	m_pp.zone_id = zone_id;
	m_pp.zoneInstance = instance_id;

	// save character position
	m_pp.x       = m_Position.x;
	m_pp.y       = m_Position.y;
	m_pp.z       = m_Position.z;
	m_pp.heading = m_Position.w;
	SaveCharacterData();

	m_lock_save_position = true;

	if (zone_id == zone->GetZoneID() && instance_id == zone->GetInstanceID()) {
		m_zone_transfer_origin_valid = false;
		// No need to ask worldserver if we're zoning to ourselves (most
		// likely to a bind point), also fixes a bug since the default response was failure
		auto outapp = new EQApplicationPacket(OP_ZoneChange, sizeof(ZoneChange_Struct));
		ZoneChange_Struct* zc2 = (ZoneChange_Struct*) outapp->pBuffer;
		strcpy(zc2->char_name, GetName());
		zc2->zoneID = zone_id;
		zc2->instanceID = instance_id;
		zc2->success = 1;
		outapp->priority = 6;
		FastQueuePacket(&outapp);
	} else {
		// vesuvias - zoneing to another zone so we need to the let the world server
		//handle things with the client for a while
		auto pack = new ServerPacket(ServerOP_ZoneToZoneRequest, sizeof(ZoneToZone_Struct));
		ZoneToZone_Struct *ztz = (ZoneToZone_Struct *)pack->pBuffer;
		ztz->response = 0;
		ztz->current_zone_id = zone->GetZoneID();
		ztz->current_instance_id = zone->GetInstanceID();
		ztz->requested_zone_id = zone_id;
		ztz->requested_instance_id = instance_id;
		ztz->admin = admin;
		ztz->ignorerestrictions = ignore_r;
		strcpy(ztz->name, GetName());
		ztz->guild_id = GuildID();
		worldserver.SendPacket(pack);
		safe_delete(pack);
	}

	//reset to unsolicited.
	zone_mode = ZoneUnsolicited;
	m_ZoneSummonLocation = glm::vec4();
	zonesummon_id = 0;
	zonesummon_instance_id = 0;
	zonesummon_ignorerestrictions = 0;

	// this simply resets the zone shutdown timer
	zone->ResetShutdownTimer();
}

void Client::MovePC(const char* zonename, float x, float y, float z, float heading, uint8 ignorerestrictions, ZoneMode zm) {
	// Same-zone teleports/banishes (e.g. Trakanon's Banishing Touch, spell 6791) must keep
	// the current instance, otherwise the client is dropped to the base zone (instance 0).
	// Mirrors the zone-point logic in Client::SendZonePoints (zone/client.cpp:8490).
	const uint32 zone_id     = ZoneID(zonename);
	const uint32 instance_id = (zone_id == zone->GetZoneID()) ? zone->GetInstanceID() : 0;
	ProcessMovePC(zone_id, instance_id, x, y, z, heading, ignorerestrictions, zm);
}

//designed for in zone moving
void Client::MovePC(float x, float y, float z, float heading, uint8 ignorerestrictions, ZoneMode zm) {
	ProcessMovePC(zone->GetZoneID(), zone->GetInstanceID(), x, y, z, heading, ignorerestrictions, zm);
}

void Client::MovePC(uint32 zoneID, float x, float y, float z, float heading, uint8 ignorerestrictions, ZoneMode zm) {
	// Same-zone script teleports (quest::movepc / eq.movepc into the zone we are already in) must
	// keep the current instance, otherwise the client is dropped into the base zone (instance 0)
	// and the encounter it was pulled out of cannot be finished. Mirrors Client::MovePC(const char*).
	const uint32 instance_id = (zoneID == zone->GetZoneID()) ? zone->GetInstanceID() : 0;
	ProcessMovePC(zoneID, instance_id, x, y, z, heading, ignorerestrictions, zm);
}

void Client::MovePC(uint32 zoneID, uint32 instanceID, float x, float y, float z, float heading, uint8 ignorerestrictions, ZoneMode zm){
	ProcessMovePC(zoneID, instanceID, x, y, z, heading, ignorerestrictions, zm);
}

void Client::MoveZone(const char *zone_short_name, const glm::vec4 &location) {
	const bool use_coordinates = (
		location.x != 0.0f ||
		location.y != 0.0f ||
		location.z != 0.0f ||
		location.w != 0.0f
	);

	const ZoneMode zone_type = use_coordinates ? ZoneSolicited : ZoneToSafeCoords;

	ProcessMovePC(ZoneID(zone_short_name), 0, location.x, location.y, location.z, location.w, 3, zone_type);
}

void Client::MoveZoneGroup(const char *zone_short_name, const glm::vec4 &location) {
	Group* g = GetGroup();
	if (!g) {
		MoveZone(zone_short_name, location);
	} else {
		for (const auto& gm : g->members) {
			if (gm && gm->IsClient()) {
				Client* c = gm->CastToClient();
				c->MoveZone(zone_short_name, location);
			}
		}
	}
}

void Client::MoveZoneRaid(const char *zone_short_name, const glm::vec4 &location) {
	Raid* r = GetRaid();
	if (!r) {
		MoveZone(zone_short_name, location);
	} else {
		for (const auto& rm : r->members) {
			if (rm.member && rm.member->IsClient()) {
				Client* c = rm.member->CastToClient();
				c->MoveZone(zone_short_name, location);
			}
		}
	}
}

void Client::MoveZoneInstance(uint16 instance_id, const glm::vec4 &location) {
	if (!database.CheckInstanceByCharID(instance_id, CharacterID())) {
		database.AddClientToInstance(instance_id, CharacterID());
	}

	const bool use_coordinates = (
		location.x != 0.0f ||
		location.y != 0.0f ||
		location.z != 0.0f ||
		location.w != 0.0f
	);

	const ZoneMode zone_type = use_coordinates ? ZoneSolicited : ZoneToSafeCoords;

	ProcessMovePC(database.GetInstanceZoneID(instance_id), instance_id, location.x, location.y, location.z, location.w, 3, zone_type);
}

void Client::MoveZoneInstanceGroup(uint16 instance_id, const glm::vec4 &location) {
	Group* g = GetGroup();
	if (!g) {
		MoveZoneInstance(instance_id, location);
	} else {
		for (const auto& gm : g->members) {
			if (gm && gm->IsClient()) {
				Client* c = gm->CastToClient();
				c->MoveZoneInstance(instance_id, location);
			}
		}
	}
}

void Client::MoveZoneInstanceRaid(uint16 instance_id, const glm::vec4 &location) {
	Raid* r = GetRaid();
	if (!r) {
		MoveZoneInstance(instance_id, location);
	} else {
		for (const auto& rm : r->members) {
			if (rm.member && rm.member->IsClient()) {
				Client* c = rm.member->CastToClient();
				c->MoveZoneInstance(instance_id, location);
			}
		}
	}
}

bool Client::IsDreadspireDoorOrigin(DreadspireDoorAdmission admission) const
{
	return zone && zone->GetInstanceID() == 0 && zone->GetInstanceVersion() == 0 &&
		((admission == DreadspireDoorAdmission::HiveWeb && zone->GetZoneID() == 354) ||
		 (admission == DreadspireDoorAdmission::StonerootInvitation && zone->GetZoneID() == 358));
}

void Client::EnterDreadspireFromDoor(DreadspireDoorAdmission admission, const glm::vec4 &destination)
{
	ProcessMovePC(351, 0, destination.x, destination.y, destination.z, destination.w, 0, ZoneSolicited, admission);
}

void Client::ProcessMovePC(uint32 zoneID, uint32 instance_id, float x, float y, float z, float heading, uint8 ignorerestrictions, ZoneMode zm, DreadspireDoorAdmission admission)
{
	m_dreadspire_door_pending = DreadspireDoorAdmission::None;
	// From what I have read, dragged corpses should stay with the player for Intra-zone summons etc, but we can
	// implement that later.
	ClearDraggedCorpses();

	// Added to ensure that if a player is moved (ported, gmmove, etc) and they are an active trader or buyer, they will
	// be removed from future transactions.
	if (IsTrader()) {
		TraderEndTrader();
	}

	if (IsBuyer()) {
		ToggleBuyerMode(false);
	}

	if(zoneID == 0)
		zoneID = zone->GetZoneID();

	if(zoneID == zone->GetZoneID() && instance_id == zone->GetInstanceID()) {
		// TODO: Determine if this condition is necessary.
		if(IsAIControlled()) {
			GMMove(x, y, z);
			return;
		}

		if(zm != SummonPC && GetPetID() != 0) {
			//if they have a pet and they are staying in zone, move with them
			Mob *p = GetPet();
			if(p != nullptr){
				p->SetPetOrder(SPO_Follow);
				p->GMMove(x+15, y, z);	//so it dosent have to run across the map.
			}
		}
	}

	switch(zm) {
		case GateToBindPoint:
			ZonePC(zoneID, instance_id, x, y, z, heading, ignorerestrictions, zm);
			break;
		case EvacToSafeCoords:
		case ZoneToSafeCoords:
			ZonePC(zoneID, instance_id, x, y, z, heading, ignorerestrictions, zm);
			break;
		case GMSummon:
			Message(Chat::Yellow, "You have been summoned by a GM!");
			ZonePC(zoneID, instance_id, x, y, z, heading, ignorerestrictions, zm);
			break;
		case GMHiddenSummon:
			ZonePC(zoneID, instance_id, x, y, z, heading, ignorerestrictions, zm);
			break;
		case ZoneToBindPoint:
			ZonePC(zoneID, instance_id, x, y, z, heading, ignorerestrictions, zm);
			break;
		case ZoneSolicited:
			ZonePC(zoneID, instance_id, x, y, z, heading, ignorerestrictions, zm, admission);
			break;
		case SummonPC:
			MessageString(Chat::Yellow, PLAYER_SUMMONED);
			ZonePC(zoneID, instance_id, x, y, z, heading, ignorerestrictions, zm);
			break;
		case Rewind:
			Message(Chat::Yellow, "Rewinding to previous location.");
			ZonePC(zoneID, instance_id, x, y, z, heading, ignorerestrictions, zm);
			break;
		default:
			LogError("Received a request to perform an unsupported client zone operation");
			break;
	}
}

void Client::ZonePC(uint32 zoneID, uint32 instance_id, float x, float y, float z, float heading, uint8 ignorerestrictions, ZoneMode zm, DreadspireDoorAdmission admission) {
	m_dreadspire_door_pending = DreadspireDoorAdmission::None;
	bool ReadyToZone = true;
	int iZoneNameLength = 0;
	const char*	pShortZoneName = nullptr;
	char* pZoneName = nullptr;

	pShortZoneName = ZoneName(zoneID);

	auto zd = GetZoneVersionWithFallback(zoneID, zone->GetInstanceVersion());
	if (zd) {
		pZoneName = strcpy(new char[zd->long_name.length() + 1], zd->long_name.c_str());
	}

	const bool   instance_unspecified = (instance_id == 0);
	const uint32 pre_routing_zone_id  = zoneID;
	if (WorldContentService::Instance()->ResolveZoneRouting(zoneID, instance_id, GetLevel())) {
		if (zoneID != pre_routing_zone_id) {
			// routed to a different zone, re-resolve the long name sent to the client
			safe_delete_array(pZoneName);
			pZoneName = nullptr;
			zd = GetZoneVersionWithFallback(zoneID, zone->GetInstanceVersion());
			if (zd) {
				pZoneName = strcpy(new char[zd->long_name.length() + 1], zd->long_name.c_str());
			}
		}

		LogZoning(
			"Client caught zone routing middleware [{}] zone_id [{}] instance_id [{}] x [{}] y [{}] z [{}] heading [{}] ignorerestrictions [{}] zone_mode [{}]",
			GetCleanName(),
			zoneID,
			instance_id,
			x,
			y,
			z,
			heading,
			ignorerestrictions,
			static_cast<int>(zm)
		);

		// If we are zoning to the same zone, use the current instance when none was specified.
		// Restricted to teleport-style modes so death/bind moves are unaffected.
		if (instance_unspecified && zoneID == zone->GetZoneID() &&
			(zm == ZoneSolicited || zm == ZoneToSafeCoords || zm == EvacToSafeCoords)) {
			instance_id = zone->GetInstanceID();
		}
	}

	// zone sharding
	if (zoneID == zd->zoneidnumber &&
		instance_id == 0 &&
		zd->shard_at_player_count > 0) {

		bool found_shard = false;
		auto results     = CharacterDataRepository::GetInstanceZonePlayerCounts(database, zoneID);

		LogZoning("Zone sharding results count [{}]", results.size());

		uint64_t shard_instance_duration = 3155760000;

		for (auto &e: results) {
			LogZoning(
				"Zone sharding results [{}] ({}) instance_id [{}] player_count [{}]",
				ZoneName(e.zone_id) ? ZoneName(e.zone_id) : "Unknown",
				e.zone_id,
				e.instance_id,
				e.player_count
			);

			if (e.player_count < zd->shard_at_player_count) {
				instance_id = e.instance_id;

				database.AddClientToInstance(instance_id, CharacterID());

				LogZoning(
					"Client [{}] attempting zone to sharded zone > instance_id [{}] zone [{}] ({})",
					GetCleanName(),
					instance_id,
					ZoneName(zoneID) ? ZoneName(zoneID) : "Unknown",
					zoneID
				);

				found_shard = true;
				break;
			}
		}

		if (!found_shard) {
			uint16 new_instance_id = 0;
			database.GetUnusedInstanceID(new_instance_id);
			database.CreateInstance(new_instance_id, zoneID, zd->version, shard_instance_duration);
			database.AddClientToInstance(new_instance_id, CharacterID());
			instance_id = new_instance_id;
			LogZoning(
				"Client [{}] creating new sharded zone > instance_id [{}] zone [{}] ({})",
				GetCleanName(),
				new_instance_id,
				ZoneName(zoneID) ? ZoneName(zoneID) : "Unknown",
				zoneID
			);
		}
	}

	// passed from zone shard request to normal zone
	if (instance_id == -1) {
		instance_id = 0;
	}

	LogInfo(
		"Client [{}] zone_id [{}] instance_id [{}] x [{}] y [{}] z [{}] heading [{}] ignorerestrictions [{}] zone_mode [{}]",
		GetCleanName(),
		zoneID,
		instance_id,
		x,
		y,
		z,
		heading,
		ignorerestrictions,
		static_cast<int>(zm)
	);

	cheat_manager.SetExemptStatus(Port, true);

	if(!pZoneName) {
		Message(Chat::Red, "Invalid zone number specified");
		safe_delete_array(pZoneName);
		return;
	}
	iZoneNameLength = strlen(pZoneName);
	// GM/bind modes below also overwrite m_Position before OP_ZoneChange.
	m_zone_transfer_origin = m_Position;
	m_zone_transfer_origin_valid = true;
	glm::vec4 zone_safe_point;
	switch(zm) {
		case EvacToSafeCoords:
		case ZoneToSafeCoords:
			zone_safe_point = zone->GetSafePoint();
			x = zone_safe_point.x;
			y = zone_safe_point.y;
			z = zone_safe_point.z;
			heading = zone_safe_point.w;
			break;
		case GMSummon:
		case GMHiddenSummon:
			m_Position = glm::vec4(x, y, z, heading);
			m_ZoneSummonLocation = m_Position;
			zonesummon_id = zoneID;
			zonesummon_instance_id = instance_id;
			zonesummon_ignorerestrictions = 1;
			break;
		case ZoneSolicited:
			m_ZoneSummonLocation = glm::vec4(x, y, z, heading);
			zonesummon_id = zoneID;
			zonesummon_instance_id = instance_id;
			zonesummon_ignorerestrictions = ignorerestrictions;
			break;
		case GateToBindPoint:
			x = m_Position.x = m_pp.binds[0].x;
			y = m_Position.y = m_pp.binds[0].y;
			z = m_Position.z = m_pp.binds[0].z;
			heading = m_pp.binds[0].heading;
			break;
		case ZoneToBindPoint:
			x = m_Position.x = m_pp.binds[0].x;
			y = m_Position.y = m_pp.binds[0].y;
			z = m_Position.z = m_pp.binds[0].z;
			heading = m_pp.binds[0].heading;
			zonesummon_ignorerestrictions = 1;
			LogDebug("Player [{}] has died and will be zoned to bind point in zone: [{}] at LOC x=[{}], y=[{}], z=[{}], heading=[{}]",
					GetName(), pZoneName, m_pp.binds[0].x, m_pp.binds[0].y, m_pp.binds[0].z, m_pp.binds[0].heading);
			break;
		case SummonPC:
			m_ZoneSummonLocation = glm::vec4(x, y, z, heading);
			m_Position = m_ZoneSummonLocation;
			break;
		case Rewind:
			LogDebug("[{}] has requested a /rewind from [{}], [{}], [{}], to [{}], [{}], [{}] in [{}]", GetName(),
					m_Position.x, m_Position.y, m_Position.z,
					m_RewindLocation.x, m_RewindLocation.y, m_RewindLocation.z, zone->GetShortName());
			m_ZoneSummonLocation = glm::vec4(x, y, z, heading);
			m_Position = m_ZoneSummonLocation;
			break;
		default:
			LogError("Client::ZonePC() received a reguest to perform an unsupported client zone operation");
			ReadyToZone = false;
			break;
	}

	// level routing redirected us to a replacement zone with its own coordinate space
	// (e.g. nro -> northro): the destination coords are meaningless there, so land on
	// the target zone's safe point instead (GM summons keep their coords)
	if (zd && zoneID != pre_routing_zone_id && zm != GMSummon && zm != GMHiddenSummon) {
		x                   = zd->safe_x;
		y                   = zd->safe_y;
		z                   = zd->safe_z;
		heading             = zd->safe_heading;
		m_Position          = glm::vec4(x, y, z, heading);
		m_ZoneSummonLocation = m_Position;
	}

	if (ReadyToZone)
	{
		//if client is looting, we need to send an end loot
		if (IsLooting())
		{
			Entity* entity = entity_list.GetID(entity_id_being_looted);
			if (entity == 0)
			{
				LogDebug("OP_EndLootRequest: Corpse with id of {} not found for {}.", entity_id_being_looted, GetCleanName());
				if (ClientVersion() >= EQ::versions::ClientVersion::SoD)
					Corpse::SendEndLootErrorPacket(this);
				else
					Corpse::SendLootReqErrorPacket(this);
			}
			else if (!entity->IsCorpse())
			{
				LogDebug("OP_EndLootRequest: Entity with id of {} was not corpse for {}.", entity_id_being_looted, GetCleanName());
				Corpse::SendLootReqErrorPacket(this);
			}
			else
			{
				Corpse::SendEndLootErrorPacket(this);
				entity->CastToCorpse()->EndLoot(this, nullptr);
			}
			SetLooting(0);
		}

		zone_mode = zm;
		if (zm == ZoneSolicited && zoneID == 351 && instance_id == 0 && IsDreadspireDoorOrigin(admission)) {
			m_dreadspire_door_pending = admission;
		}
		if (zm == ZoneToBindPoint) {
			auto outapp = new EQApplicationPacket(OP_ZonePlayerToBind,
							      sizeof(ZonePlayerToBind_Struct) + iZoneNameLength);
			ZonePlayerToBind_Struct* gmg = (ZonePlayerToBind_Struct*) outapp->pBuffer;

			// If we are SoF and later and are respawning from hover, we want the real zone ID, else zero to use the old hack.
			//
			if(zone->GetZoneID() == zoneID) {
				if ((ClientVersionBit() & EQ::versions::maskSoFAndLater) && (!RuleB(Character, RespawnFromHover) || !IsHoveringForRespawn()))
					gmg->bind_zone_id = 0;
				else
					gmg->bind_zone_id = zoneID;
			} else {
				gmg->bind_zone_id = zoneID;
			}

			gmg->x = x;
			gmg->y = y;
			gmg->z = z;
			gmg->heading = heading;
			strcpy(gmg->zone_name, pZoneName);

			outapp->priority = 6;
			FastQueuePacket(&outapp);
		}
		else if (zm == ZoneSolicited || zm == ZoneToSafeCoords) {
			auto outapp = new EQApplicationPacket(OP_RequestClientZoneChange, sizeof(RequestClientZoneChange_Struct));
			RequestClientZoneChange_Struct* gmg = (RequestClientZoneChange_Struct*) outapp->pBuffer;

			gmg->zone_id = zoneID;
			gmg->x = x;
			gmg->y = y;
			gmg->z = z;
			gmg->heading = heading;
			gmg->instance_id = instance_id;
			gmg->type = 0x01;				//an observed value, not sure of meaning

			LogZoning(
				"Player [{}] has requested zoning to zone_id [{}] instance_id [{}] x [{}] y [{}] z [{}] heading [{}]",
				GetCleanName(),
				zoneID,
				instance_id,
				x,
				y,
				z,
				heading
			);

			outapp->priority = 6;
			FastQueuePacket(&outapp);
		}
		else if(zm == EvacToSafeCoords) {
			auto outapp = new EQApplicationPacket(OP_RequestClientZoneChange, sizeof(RequestClientZoneChange_Struct));
			RequestClientZoneChange_Struct* gmg = (RequestClientZoneChange_Struct*) outapp->pBuffer;

			// if we are in the same zone we want to evac to, client will not send OP_ZoneChange back to do an actual
			// zoning of the client, so we have to send a viable zoneid that the client *could* zone to to make it believe
			// we are leaving the zone, even though we are not. We have to do this because we are missing the correct op code
			// and struct that should be used for evac/succor.
			// 213 is Plane of War
			// 76 is orignial Plane of Hate
			// WildcardX 27 January 2008. Tested this for 6.2 and Titanium clients.

			if (GetZoneID() == 1) {
				gmg->zone_id = 2;
			} else {
				gmg->zone_id = 1;
			}

			gmg->x = x;
			gmg->y = y;
			gmg->z = z;
			gmg->heading = heading;
			gmg->instance_id = instance_id;
			gmg->type = 0x01;				// '0x01' was an observed value for the type field, not sure of meaning

			// we hide the real zone/instance we want to evac/succor to here
			zonesummon_id = zoneID;
			zonesummon_instance_id = instance_id;

			outapp->priority = 6;
			FastQueuePacket(&outapp);
		}
		else {
			if(zoneID == GetZoneID()) {
				//properly handle proximities
				entity_list.ProcessMove(this, glm::vec3(m_Position));
				m_Proximity = glm::vec3(m_Position);

				//send out updates to people in zone.
				SentPositionPacket(0.0f, 0.0f, 0.0f, 0.0f, 0);
			}

			auto outapp =
			    new EQApplicationPacket(OP_RequestClientZoneChange, sizeof(RequestClientZoneChange_Struct));
			RequestClientZoneChange_Struct* gmg = (RequestClientZoneChange_Struct*) outapp->pBuffer;

			gmg->zone_id = zoneID;
			gmg->x = x;
			gmg->y = y;
			gmg->z = z;
			gmg->heading = heading;
			gmg->instance_id = instance_id;
			gmg->type = 0x01;	//an observed value, not sure of meaning
			outapp->priority = 6;
			FastQueuePacket(&outapp);
		}

		LogDebug("Player [{}] has requested a zoning to LOC x=[{}], y=[{}], z=[{}], heading=[{}] in zoneid=[{}]", GetName(), x, y, z, heading, zoneID);
		//Clear zonesummon variables if we're zoning to our own zone
		//Client wont generate a zone change packet to the server in this case so
		//They aren't needed and it keeps behavior on next zone attempt from being undefined.
		if(zoneID == zone->GetZoneID() && instance_id == zone->GetInstanceID())
		{
			if(zm != EvacToSafeCoords && zm != ZoneToSafeCoords && zm != ZoneToBindPoint)
			{
				m_zone_transfer_origin_valid = false;
				m_ZoneSummonLocation = glm::vec4();
				zonesummon_id = 0;
				zonesummon_instance_id = 0;
				zonesummon_ignorerestrictions = 0;
				zone_mode = ZoneUnsolicited;
			}
		}
	}

	safe_delete_array(pZoneName);
}

void Client::GoToSafeCoords(uint16 zone_id, uint16 instance_id)
{
	if (zone_id == 0) {
		zone_id = zone->GetZoneID();
	}

	MovePC(zone_id, instance_id, 0.0f, 0.0f, 0.0f, 0.0f, 0, ZoneToSafeCoords);
}


void Mob::Gate(uint8 bind_number) {
	GoToBind(bind_number);
	if (RuleB(NPC, NPCHealOnGate) && IsNPC() && GetHPRatio() <= RuleR(NPC, NPCHealOnGateAmount)) {
		auto HealAmount = (RuleR(NPC, NPCHealOnGateAmount) / 100);
		SetHP(int64(GetMaxHP() * HealAmount));
	}
}

void Client::Gate(uint8 bind_number) {
	entity_list.RemoveFromTargets(this, true);
	Mob::Gate(bind_number);
}

void NPC::Gate(uint8 bind_number) {
	entity_list.MessageCloseString(this, true, RuleI(Range, SpellMessages), Chat::Spells, GATES, GetCleanName());

	Mob::Gate(bind_number);
}

void Client::SetBindPoint(int bind_number, int to_zone, int to_instance, const glm::vec3 &location)
{
	if (bind_number < 0 || bind_number >= 4) {
		bind_number = 0;
	}

	if (to_zone == -1) {
		m_pp.binds[bind_number].zone_id     = zone->GetZoneID();
		m_pp.binds[bind_number].instance_id = (zone->GetInstanceID() != 0 && zone->IsInstancePersistent())? zone->GetInstanceID() : 0;
		m_pp.binds[bind_number].x           = m_Position.x;
		m_pp.binds[bind_number].y           = m_Position.y;
		m_pp.binds[bind_number].z           = m_Position.z;
		m_pp.binds[bind_number].heading     = GetHeading();
	}
	else {
		m_pp.binds[bind_number].zone_id     = to_zone;
		m_pp.binds[bind_number].instance_id = to_instance;
		m_pp.binds[bind_number].x           = location.x;
		m_pp.binds[bind_number].y           = location.y;
		m_pp.binds[bind_number].z           = location.z;
		m_pp.binds[bind_number].heading     = GetHeading();
	}

	database.SaveCharacterBinds(this);
}

void Client::SetBindPoint2(int bind_number, int to_zone, int to_instance, const glm::vec4 &location)
{
	if (bind_number < 0 || bind_number >= 4)
		bind_number = 0;

	if (to_zone == -1) {
		m_pp.binds[bind_number].zone_id = zone->GetZoneID();
		m_pp.binds[bind_number].instance_id = (zone->GetInstanceID() != 0 && zone->IsInstancePersistent()) ? zone->GetInstanceID() : 0;
		m_pp.binds[bind_number].x = m_Position.x;
		m_pp.binds[bind_number].y = m_Position.y;
		m_pp.binds[bind_number].z = m_Position.z;
		m_pp.binds[bind_number].heading = m_Position.w;
	} else {
		m_pp.binds[bind_number].zone_id = to_zone;
		m_pp.binds[bind_number].instance_id = to_instance;
		m_pp.binds[bind_number].x = location.x;
		m_pp.binds[bind_number].y = location.y;
		m_pp.binds[bind_number].z = location.z;
		m_pp.binds[bind_number].heading = location.w;
	}

	database.SaveCharacterBinds(this);
}

void Client::GoToBind(uint8 bind_number) {
	// if the bind number is invalid, use the primary bind
	if(bind_number > 4)
		bind_number = 0;

	// move the client, which will zone them if needed.
	// ignore restrictions on the zone request..?
	if(bind_number == 0)
		MovePC(
			m_pp.binds[0].zone_id,
			m_pp.binds[0].instance_id,
			0.0f,
			0.0f,
			0.0f,
			0.0f,
			1,
			GateToBindPoint
		);
	else
		MovePC(
			m_pp.binds[bind_number].zone_id,
			m_pp.binds[bind_number].instance_id,
			m_pp.binds[bind_number].x,
			m_pp.binds[bind_number].y,
			m_pp.binds[bind_number].z,
			m_pp.binds[bind_number].heading,
			1
		);
}

void Client::GoToDeath() {
	MovePC(m_pp.binds[0].zone_id, m_pp.binds[0].instance_id, 0.0f, 0.0f, 0.0f, 0.0f, 1, ZoneToBindPoint);
}

void Client::ClearZoneFlag(uint32 zone_id)
{
	if (!HasZoneFlag(zone_id)) {
		return;
	}

	zone_flags.erase(zone_id);

	ZoneFlagsRepository::DeleteWhere(
		database,
		fmt::format(
			"`charID` = {} AND `zoneID` = {}",
			CharacterID(),
			zone_id
		)
	);
}

bool Client::HasZoneFlag(uint32 zone_id) const
{
	return zone_flags.find(zone_id) != zone_flags.end();
}

void Client::LoadZoneFlags()
{
	const auto& l = ZoneFlagsRepository::GetWhere(
		database,
		fmt::format(
			"`charID` = {}",
			CharacterID()
		)
	);

	zone_flags.clear();

	for (const auto& e : l) {
		zone_flags.insert(e.zoneID);
	}
}

void Client::SendZoneFlagInfo(Client* to) const
{
	if (zone_flags.empty()) {
		to->Message(
			Chat::White,
			fmt::format(
				"{} {} no zone flags.",
				to->GetTargetDescription(const_cast<Mob*>(CastToMob()), TargetDescriptionType::UCYou),
				to == this ? "have" : "has"
			).c_str()
		);
		return;
	}

	to->Message(
		Chat::White,
		fmt::format(
			"{} {} the following zone flags:",
			to->GetTargetDescription(const_cast<Mob*>(CastToMob()), TargetDescriptionType::UCYou),
			to == this ? "have" : "has"
		).c_str()
	);

	uint32 flag_count = 0;

	for (const auto& zone_id : zone_flags) {
		const uint32 flag_number = (flag_count + 1);

		const auto& z = GetZone(zone_id);

		if (z) {
			const std::string& flag_name = z->flag_needed;

			to->Message(
				Chat::White,
				fmt::format(
					"Flag {} | Zone: {} ({}) ID: {}{}",
					flag_number,
					z->long_name,
					z->short_name,
					zone_id,
					(
						!flag_name.empty() ?
						fmt::format(
							" Flag Required: {}",
							flag_name
						) :
						""
					)
				).c_str()
			);
			flag_count++;
		}
	}

	to->Message(
		Chat::White,
		fmt::format(
			"{} Zone flag{} found for {}.",
			flag_count,
			flag_count != 1 ? "s" : "",
			to->GetTargetDescription(const_cast<Mob*>(CastToMob()))
		).c_str()
	);
}

void Client::SetZoneFlag(uint32 zone_id)
{
	if (HasZoneFlag(zone_id)) {
		return;
	}

	zone_flags.insert(zone_id);

	ZoneFlagsRepository::InsertOne(
		database,
		ZoneFlagsRepository::ZoneFlags{
			.charID = static_cast<int32_t>(CharacterID()),
			.zoneID = static_cast<int32_t>(zone_id)
		}
	);
}

void Client::ClearPEQZoneFlag(uint32 zone_id) {
	if (!HasPEQZoneFlag(zone_id)) {
		return;
	}

	peqzone_flags.erase(zone_id);

	if (!CharacterPeqzoneFlagsRepository::DeleteFlag(database, CharacterID(), zone_id)) {
		LogError("MySQL Error while trying to clear PEQZone flag for [{}]", GetName());
	}
}

bool Client::HasPEQZoneFlag(uint32 zone_id) const {
	return peqzone_flags.find(zone_id) != peqzone_flags.end();
}

void Client::LoadPEQZoneFlags() {
	const auto l = CharacterPeqzoneFlagsRepository::GetWhere(
		database,
		fmt::format(
			"id = {}",
			CharacterID()
		)
	);
	if (l.empty()) {
		return;
	}

	peqzone_flags.clear();

	for (const auto& f : l) {
		peqzone_flags.insert(f.zone_id);
	}
}

void Client::SendPEQZoneFlagInfo(Client *to) const {
	if (peqzone_flags.empty()) {
		to->Message(
			Chat::White,
			fmt::format(
				"{} {} no PEQZone Flags.",
				to == this ? "You" : GetName(),
				to == this ? "have" : "has"
			).c_str()
		);
		return;
	}

	to->Message(
		Chat::White,
		fmt::format(
			"{} {} the following PEQZone Flags:",
			to == this ? "You" : GetName(),
			to == this ? "have" : "has"
		).c_str()
	);

	int flag_count = 0;
	for (const auto& zone_id : peqzone_flags) {
		int flag_number = (flag_count + 1);
		std::string zone_short_name = ZoneName(zone_id, true);
		if (zone_short_name != "UNKNOWN") {
			std::string zone_long_name = ZoneLongName(zone_id);
			to->Message(
				Chat::White,
				fmt::format(
					"Flag {} | Zone: {} ({}) ID: {}",
					flag_number,
					zone_long_name,
					zone_short_name,
					zone_id
				).c_str()
			);
			flag_count++;
		}
	}

	to->Message(
		Chat::White,
		fmt::format(
			"{} {} {} PEQZone Flags.",
			to == this ? "You" : GetName(),
			to == this ? "have" : "has",
			flag_count
		).c_str()
	);
}

void Client::SetPEQZoneFlag(uint32 zone_id) {
	if (HasPEQZoneFlag(zone_id)) {
		return;
	}

	peqzone_flags.insert(zone_id);

	auto f = CharacterPeqzoneFlagsRepository::NewEntity();

	f.id = CharacterID();
	f.zone_id = zone_id;

	if (!CharacterPeqzoneFlagsRepository::InsertOne(database, f).id) {
		LogError("MySQL Error while trying to set zone flag for [{}]", GetName());
	}
}

bool Client::CanEnterZone(const std::string& zone_short_name, int16 instance_version) {
	// Ashengate wings: check every invited member at zone-in (fork parity).
	if (zone_short_name.empty() && zone && zone->GetZoneID() == TssAshengate::ZoneID) {
		const auto* wing = TssAshengate::FindWing(zone->GetInstanceVersion());
		if (wing && !TssAshengate::CanEnter(*this, *wing, zone->GetInstanceID())) {
			return false;
		}
	}

	//check some critial rules to see if this char needs to be booted from the zone
	//check some critial rules to see if this char needs to be booted from the zone
	//only enforce rules here which are serious enough to warrant being kicked from
	//the zone

	// The GM flag itself is the zone-anywhere pass. Gating this on Admin() alone
	// still kicked GMs whose status is under GM:MinStatusToZoneAnywhere (250) out
	// of any zone carrying min_status 255 -- the hard lock on every expansion
	// past SoF (Korafax/discord among them). No zone is forbidden to a GM.
	if (GetGM() || Admin() >= RuleI(GM, MinStatusToZoneAnywhere)) {
		return true;
	}

	const auto requested_version = instance_version == -1 ? zone->GetInstanceVersion() : instance_version;
	auto z = GetZoneVersionWithFallback(
		zone_short_name.empty() ? ZoneID(zone->GetShortName()) : ZoneID(zone_short_name),
		requested_version
	);

	if (!z) {
		return false;
	}

	// Check public access on ordinary preflight and on arrival or relog.
	const bool public_zone = requested_version == 0 &&
		(!zone_short_name.empty() || zone->GetInstanceID() == 0);
	if (!GetGM() && public_zone && !CanEnterUnderfootPublicZone(z->zoneidnumber)) {
		return false;
	}

	if (!GetGM() && zone_short_name.empty() && UnderfootBrellRaid::KeyedRaid(z->zoneidnumber, requested_version) &&
		!CanEnterUnderfootBrellRaid(z->zoneidnumber, zone->GetInstanceID(), requested_version)) {
		return false;
	}

	if (!GetGM() && GetLevel() < z->min_level) {
		LogInfo(
			"Character [{}] does not meet minimum level requirement ([{}] < [{}])!",
			GetCleanName(),
			GetLevel(),
			z->min_level
		);
		return false;
	}

	if (!GetGM() && GetLevel() > z->max_level) {
		LogInfo(
			"Character [{}] does not meet maximum level requirement ([{}] > [{}])!",
			GetCleanName(),
			GetLevel(),
			z->max_level
		);
		return false;
	}

	if (SodProgression::AnyGroupSliceEnabled() && !GetGM() &&
		SodProgression::IsSodZone(z->zoneidnumber)) {
		// An empty destination is the current-zone arrival/login check, not
		// destination preflight. Never borrow another matching instance's
		// membership on saved, internal or GM-directed arrival.
		const bool arrival = zone_short_name.empty();
		const auto sod_version = arrival ? zone->GetInstanceVersion() :
			(instance_version == -1 ? zone->GetInstanceVersion() : instance_version);
		const uint32 sod_instance = arrival ? zone->GetInstanceID() : 0;
		if (arrival && sod_instance &&
			(!database.VerifyInstanceAlive(sod_instance, CharacterID()) ||
			 !database.VerifyZoneInstance(z->zoneidnumber, sod_instance))) return false;
		if (!CanEnterSodProgressionZone(z->zoneidnumber, sod_version, sod_instance, !arrival)) return false;
	}

	if (Admin() < z->min_status) {
		LogInfo(
			"Character [{}] does not meet minimum status requirement ([{}] < [{}])!",
			GetCleanName(),
			Admin(),
			z->min_status
		);
		return false;
	}

	if (
		!GetGM() &&
		!z->flag_needed.empty() &&
		Strings::IsNumber(z->flag_needed) &&
		Strings::ToBool(z->flag_needed) &&
		!HasZoneFlag(z->zoneidnumber)
	) {
		LogInfo(
			"Character [{}] does not have the flag to be in this zone [{}]!",
			GetCleanName(),
			z->flag_needed
		);
		return false;
	}

	return true;
}
