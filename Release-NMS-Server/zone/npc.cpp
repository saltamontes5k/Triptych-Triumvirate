/*	EQEMu: Everquest Server Emulator
	Copyright (C) 2001-2002 EQEMu Development Team (http://eqemu.org)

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

#include "fungal_item_operation_source.h"
#include "../common/bodytypes.h"
#include "../common/classes.h"
#include "../common/global_define.h"
#include "../common/misc_functions.h"
#include "../common/rulesys.h"
#include "../common/seperator.h"
#include "../common/spdat.h"
#include "../common/strings.h"
#include "../common/emu_versions.h"
#include "../common/features.h"
#include "../common/item_instance.h"
#include "../common/linked_list.h"
#include "../common/servertalk.h"
#include "../common/say_link.h"
#include "../common/data_verification.h"
#include "fire_run_terminal_scene.h"
#include "fire_run_action_scene.h"
#include "fire_gotonur_say_queue.h"

#include "../common/repositories/character_parcels_containers_repository.h"
#include "../common/repositories/npc_types_repository.h"
#include "../common/repositories/spawngroup_repository.h"
#include "../common/repositories/spawn2_repository.h"
#include "../common/repositories/spawnentry_repository.h"

#include "client.h"
#include "entity.h"
#include "nms_loot_offers.h"
#include "npc.h"
#include "string_ids.h"
#include "spawn2.h"
#include "zone.h"
#include "quest_parser_collection.h"
#include "water_map.h"
#include "npc_scale_manager.h"

#include "bot.h"
#include "../common/skill_caps.h"
#include "../common/events/player_event_logs.h"
#include "../common/events/player_event_logs.h"

#include <stdio.h>
#include <string>
#include <utility>
#include <cmath>
#include <algorithm>

#ifdef _WINDOWS
#define snprintf	_snprintf
#define strncasecmp	_strnicmp
#define strcasecmp	_stricmp
#else
#include <stdlib.h>
#include <pthread.h>

#endif
#include "dialogue_window.h"

extern Zone* zone;
extern QueryServ* QServ;
extern volatile bool is_zone_loaded;
extern EntityList entity_list;

NPC::NPC(const NPCType *npc_type_data, Spawn2 *in_respawn, const glm::vec4 &position, GravityBehavior iflymode, bool IsCorpse)
	: Mob(
		  npc_type_data->name,
		  npc_type_data->lastname,
		  npc_type_data->max_hp,
		  npc_type_data->max_hp,
		  npc_type_data->gender,
		  npc_type_data->race,
		  npc_type_data->class_,
		  npc_type_data->bodytype,
		  npc_type_data->deity,
		  npc_type_data->level,
		  npc_type_data->npc_id,
		  npc_type_data->size,
		  npc_type_data->runspeed,
		  position,
		  npc_type_data->light, // innate_light
		  npc_type_data->texture,
		  npc_type_data->helmtexture,
		  npc_type_data->AC,
		  npc_type_data->ATK,
		  npc_type_data->STR,
		  npc_type_data->STA,
		  npc_type_data->DEX,
		  npc_type_data->AGI,
		  npc_type_data->INT,
		  npc_type_data->WIS,
		  npc_type_data->CHA,
		  npc_type_data->haircolor,
		  npc_type_data->beardcolor,
		  npc_type_data->eyecolor1,
		  npc_type_data->eyecolor2,
		  npc_type_data->hairstyle,
		  npc_type_data->luclinface,
		  npc_type_data->beard,
		  npc_type_data->drakkin_heritage,
		  npc_type_data->drakkin_tattoo,
		  npc_type_data->drakkin_details,
		  npc_type_data->armor_tint,
		  0,
		  npc_type_data->see_invis,            // pass see_invis/see_ivu flags to mob constructor
		  npc_type_data->see_invis_undead,
		  npc_type_data->see_hide,
		  npc_type_data->see_improved_hide,
		  npc_type_data->hp_regen,
		  npc_type_data->mana_regen,
		  npc_type_data->qglobal,
		  npc_type_data->maxlevel,
		  npc_type_data->scalerate,
		  npc_type_data->armtexture,
		  npc_type_data->bracertexture,
		  npc_type_data->handtexture,
		  npc_type_data->legtexture,
		  npc_type_data->feettexture,
		  npc_type_data->use_model,
		  npc_type_data->always_aggro,
		  npc_type_data->heroic_strikethrough,
		  npc_type_data->keeps_sold_items,
		  npc_type_data->hp_regen_per_second,
		  npc_type_data->m_npc_tint_id
	  ),
	  attacked_timer(CombatEventTimer_expire),
	  swarm_timer(100),
	  m_resumed_from_zone_suspend_shutoff_timer(10000),
	  classattack_timer(1000),
	  monkattack_timer(1000),
	  knightattack_timer(1000),
	  assist_timer(AIassistcheck_delay),
	  qglobal_purge_timer(30000),
	  send_hp_update_timer(2000),
	  enraged_timer(1000),
	  taunt_timer(TauntReuseTime * 1000),
	  m_SpawnPoint(position),
	  m_GuardPoint(-1, -1, -1, 0),
	  m_GuardPointSaved(0, 0, 0, 0)
{
	swarmInfoPtr         = nullptr;
	//What is the point of this, since the names get mangled..
	Mob *mob = entity_list.GetMob(name);
	if (mob != nullptr) {
		entity_list.RemoveEntity(mob->GetID());
	}

	int moblevel = GetLevel();

	NPCTypedata      = npc_type_data;
	NPCTypedata_ours = nullptr;
	respawn2         = in_respawn;

	swarm_timer.Disable();

	if (size <= 0.0f) {
		size = GetRaceGenderDefaultHeight(race, gender);
	}

	// lava dragon is a fixed size model and should always use its default
	// otherwise pathing issues
	if (race == Race::LavaDragon) {
		size = 5;
	}
	if (race == Race::Wurm) {
		size = 15;
	}

	SetTaunting(false);
	proximity            = nullptr;
	m_loot_copper        = 0;
	m_loot_silver        = 0;
	m_loot_gold          = 0;
	m_loot_platinum      = 0;
	max_dmg              = npc_type_data->max_dmg;
	min_dmg              = npc_type_data->min_dmg;
	attack_count         = npc_type_data->attack_count;
	grid                 = 0;
	wp_m                 = 0;
	max_wp               = 0;
	save_wp              = 0;
	spawn_group_id       = 0;
	swarmInfoPtr         = nullptr;
	spellscale           = npc_type_data->spellscale;
	healscale            = npc_type_data->healscale;
	pAggroRange          = npc_type_data->aggroradius;
	pAssistRange         = npc_type_data->assistradius;
	findable             = npc_type_data->findable;
	trackable            = npc_type_data->trackable;
	MR                   = npc_type_data->MR;
	CR                   = npc_type_data->CR;
	DR                   = npc_type_data->DR;
	FR                   = npc_type_data->FR;
	PR                   = npc_type_data->PR;
	Corrup               = npc_type_data->Corrup;
	PhR                  = npc_type_data->PhR;
	STR                  = npc_type_data->STR;
	STA                  = npc_type_data->STA;
	AGI                  = npc_type_data->AGI;
	DEX                  = npc_type_data->DEX;
	INT                  = npc_type_data->INT;
	WIS                  = npc_type_data->WIS;
	CHA                  = npc_type_data->CHA;
	npc_mana             = npc_type_data->Mana;
	m_is_underwater_only = npc_type_data->underwater;
	m_is_quest_npc       = npc_type_data->is_quest_npc;

	//quick fix of ordering if they screwed it up in the DB
	if (max_dmg < min_dmg) {
		int tmp = min_dmg;
		min_dmg = max_dmg;
		max_dmg = tmp;
	}

	// Max Level and Stat Scaling if maxlevel is set
	if (maxlevel > level) {
		LevelScale();
	}

	base_damage          = round((max_dmg - min_dmg) / 1.9);
	min_damage           = min_dmg - round(base_damage / 10.0);
	accuracy_rating      = npc_type_data->accuracy_rating;
	avoidance_rating     = npc_type_data->avoidance_rating;
	ATK                  = npc_type_data->ATK;
	heroic_strikethrough = npc_type_data->heroic_strikethrough;
	keeps_sold_items     = npc_type_data->keeps_sold_items;
	m_multiquest_enabled = npc_type_data->multiquest_enabled;
	innate_summon_timer_override = npc_type_data->summon_timer_override;

	// used for when switch back to charm
	default_ac               = npc_type_data->AC;
	default_min_dmg          = min_dmg;
	default_max_dmg          = max_dmg;
	default_attack_delay     = npc_type_data->attack_delay;
	default_accuracy_rating  = npc_type_data->accuracy_rating;
	default_avoidance_rating = npc_type_data->avoidance_rating;
	default_atk              = npc_type_data->ATK;
	strn0cpy(default_special_abilities, npc_type_data->special_abilities, 512);

	// used for when getting charmed, if 0, doesn't swap
	charm_ac               = npc_type_data->charm_ac;
	charm_min_dmg          = npc_type_data->charm_min_dmg;
	charm_max_dmg          = npc_type_data->charm_max_dmg;
	charm_attack_delay     = npc_type_data->charm_attack_delay;
	charm_accuracy_rating  = npc_type_data->charm_accuracy_rating;
	charm_avoidance_rating = npc_type_data->charm_avoidance_rating;
	charm_atk              = npc_type_data->charm_atk;

	CalcMaxMana();
	RestoreMana();

	MerchantType          = npc_type_data->merchanttype;
	merchant_open         = (
		GetClass() == Class::Merchant ||
		GetClass() == Class::DiscordMerchant ||
		GetClass() == Class::AdventureMerchant ||
		GetClass() == Class::NorrathsKeepersMerchant ||
		GetClass() == Class::DarkReignMerchant ||
		GetClass() == Class::AlternateCurrencyMerchant
	);
	adventure_template_id = npc_type_data->adventure_template;
	flymode               = iflymode;

	// If server has set a flymode in db honor it over all else.
	// If server has not set a flymde in db, and this is a boat - force floating.
	if (npc_type_data->flymode >= 0) {
		flymode = static_cast<GravityBehavior>(npc_type_data->flymode);
	}
	else if (GetIsBoat()) {
		flymode = GravityBehavior::Floating;
	}

	guard_anim            = eaStanding;

	m_roambox.max_x     = -2;
	m_roambox.max_y     = -2;
	m_roambox.min_x     = -2;
	m_roambox.min_y     = -2;
	m_roambox.distance  = 0;
	m_roambox.dest_x    = -2;
	m_roambox.dest_y    = -2;
	m_roambox.dest_z    = 0;
	m_roambox.delay     = 1000;
	m_roambox.min_delay = 1000;

	p_depop            = false;
	m_loottable_id     = npc_type_data->loottable_id;
	m_skip_global_loot = npc_type_data->skip_global_loot;
	m_skip_auto_scale  = npc_type_data->skip_auto_scale;
	rare_spawn         = npc_type_data->rare_spawn;
	rare_creature      = npc_type_data->rare_creature;
	no_target_hotkey   = npc_type_data->no_target_hotkey;
	primary_faction    = 0;
	faction_amount     = npc_type_data->faction_amount;

	SetNPCFactionID(npc_type_data->npc_faction_id);

	npc_spells_id        = 0;
	HasAISpell           = false;
	HasAISpellEffects    = false;
	innate_proc_spell_id = 0;
	m_record_loot_stats  = false;

	if (GetClass() == Class::MercenaryLiaison && RuleB(Mercs, AllowMercs) &&
		(!zone || zone->AllowMercs())) {
		LoadMercenaryTypes();
		LoadMercenaries();
	}

	SpellFocusDMG  = 0;
	SpellFocusHeal = 0;

	pet_spell_id = 0;

	delaytimer      = false;
	combat_event    = false;
	attack_speed    = npc_type_data->attack_speed;
	attack_delay    = npc_type_data->attack_delay;
	slow_mitigation = npc_type_data->slow_mitigation;

	EntityList::RemoveNumbers(name);
	entity_list.MakeNameUnique(name);

	npc_aggro = npc_type_data->npc_aggro;

	AISpellVar.fail_recast                     = static_cast<uint32>(RuleI(Spells, AI_SpellCastFinishedFailRecast));
	AISpellVar.engaged_no_sp_recast_min        = static_cast<uint32>(RuleI(Spells, AI_EngagedNoSpellMinRecast));
	AISpellVar.engaged_no_sp_recast_max        = static_cast<uint32>(RuleI(Spells, AI_EngagedNoSpellMaxRecast));
	AISpellVar.engaged_beneficial_self_chance  = static_cast<uint8> (RuleI(Spells, AI_EngagedBeneficialSelfChance));
	AISpellVar.engaged_beneficial_other_chance = static_cast<uint8> (RuleI(Spells, AI_EngagedBeneficialOtherChance));
	AISpellVar.engaged_detrimental_chance      = static_cast<uint8> (RuleI(Spells, AI_EngagedDetrimentalChance));
	AISpellVar.pursue_no_sp_recast_min         = static_cast<uint32>(RuleI(Spells, AI_PursueNoSpellMinRecast));
	AISpellVar.pursue_no_sp_recast_max         = static_cast<uint32>(RuleI(Spells, AI_PursueNoSpellMaxRecast));
	AISpellVar.pursue_detrimental_chance       = static_cast<uint8> (RuleI(Spells, AI_PursueDetrimentalChance));
	AISpellVar.idle_no_sp_recast_min           = static_cast<uint32>(RuleI(Spells, AI_IdleNoSpellMinRecast));
	AISpellVar.idle_no_sp_recast_max           = static_cast<uint32>(RuleI(Spells, AI_IdleNoSpellMaxRecast));
	AISpellVar.idle_beneficial_chance          = static_cast<uint8> (RuleI(Spells, AI_IdleBeneficialChance));

	// It's possible for IsBot() to not be set yet during Bot loading, so have to use an alternative to catch Bots
	if (!EQ::ValueWithin(npc_type_data->npc_spells_id, EQ::constants::BotSpellIDs::Warrior, EQ::constants::BotSpellIDs::Berserker)) {
		AI_Init();
		AI_Start();
	} else {
		CastToBot()->AI_Bot_Init();
		CastToBot()->AI_Bot_Start();
	}

	d_melee_texture1 = npc_type_data->d_melee_texture1;
	d_melee_texture2 = npc_type_data->d_melee_texture2;
	herosforgemodel  = npc_type_data->herosforgemodel;

	ammo_idfile = npc_type_data->ammo_idfile;
	memset(equipment, 0, sizeof(equipment));
	prim_melee_type = npc_type_data->prim_melee_type;
	sec_melee_type  = npc_type_data->sec_melee_type;
	ranged_type     = npc_type_data->ranged_type;

	// If Melee Textures are not set, set attack type to Hand to Hand as default
	if (!d_melee_texture1) {
		prim_melee_type = 28;
	}
	if (!d_melee_texture2) {
		sec_melee_type = 28;
	}

	//give NPCs skill values...
	int r;
	for (r = 0; r <= EQ::skills::HIGHEST_SKILL; r++) {
		skills[r] = SkillCaps::Instance()->GetSkillCap(GetClass(), (EQ::skills::SkillType)r, moblevel).cap;
	}
	// some overrides -- really we need to be able to set skills for mobs in the DB
	// There are some known low level SHM/BST pets that do not follow this, which supports
	// the theory of needing to be able to set skills for each mob separately
	if (IsBot()) {
		if (GetClass() != Class::Paladin && GetClass() != Class::ShadowKnight) {
			knightattack_timer.Disable();
		}
		else if (GetClass() != Class::Monk || GetLevel() < 10) {
			monkattack_timer.Disable();
		}
	}
	else {
		if (moblevel > 50) {
			skills[EQ::skills::SkillDoubleAttack] = 250;
			skills[EQ::skills::SkillDualWield] = 250;
		}
		else if (moblevel > 3) {
			skills[EQ::skills::SkillDoubleAttack] = moblevel * 5;
			skills[EQ::skills::SkillDualWield] = skills[EQ::skills::SkillDoubleAttack];
		}
		else {
			skills[EQ::skills::SkillDoubleAttack] = moblevel * 5;
		}
	}

	SetLDoNTrapped(false);
	SetLDoNTrapType(0);
	SetLDoNTrapSpellID(0);
	SetLDoNLocked(false);
	SetLDoNLockedSkill(0);
	SetLDoNTrapDetected(false);

	if (npc_type_data->trap_template > 0) {
		std::map<uint32, std::list<LDoNTrapTemplate *> >::iterator trap_ent_iter;
		std::list<LDoNTrapTemplate *> trap_list;

		trap_ent_iter = zone->ldon_trap_entry_list.find(npc_type_data->trap_template);
		if (trap_ent_iter != zone->ldon_trap_entry_list.end()) {
			trap_list = trap_ent_iter->second;
			if (trap_list.size() > 0) {
				auto trap_list_iter = trap_list.begin();
				std::advance(trap_list_iter, zone->random.Int(0, trap_list.size() - 1));
				LDoNTrapTemplate *trap_template = (*trap_list_iter);
				if (trap_template) {
					if (trap_template->spell_id > 0) {
						SetLDoNTrapped(true);
						SetLDoNTrapSpellID(trap_template->spell_id);
					} else {
						SetLDoNTrapped(false);
						SetLDoNTrapSpellID(0);
					}

					SetLDoNTrapType(static_cast<uint8>(trap_template->type));

					if (trap_template->locked > 0) {
						SetLDoNLocked(true);
						SetLDoNLockedSkill(trap_template->skill);
					} else {
						SetLDoNLocked(false);
						SetLDoNLockedSkill(0);
					}

					SetLDoNTrapDetected(false);
				}
			}
		}
	}

	reface_timer = new Timer(15000);
	reface_timer->Disable();

	qGlobals = nullptr;

	SetEmoteID(npc_type_data->emoteid);
	InitializeBuffSlots();
	CalcBonuses();

	raid_target    = npc_type_data->raid_target;
	ignore_despawn = npc_type_data->ignore_despawn;
	m_targetable   = !npc_type_data->untargetable;
	m_npc_tint_id  = npc_type_data->m_npc_tint_id;

	npc_scale_manager->ScaleNPC(this);

	RestoreMana();
	pet_assist_timer.Start(0);
	last_assist_target_id = 0;  // Initialize to no target
	last_attack_target_id = 0;	// Initialize to no target

	if (GetBodyType() == BodyType::Animal && !RuleB(NPC, AnimalsOpenDoors)) {
		m_can_open_doors = false;
	}

	GetInv().SetInventoryVersion(EQ::versions::MobVersion::RoF2);
	GetInv().SetGMInventory(false);
}

float NPC::GetRoamboxMaxX() const
{
	return m_roambox.max_x;
}

float NPC::GetRoamboxMaxY() const
{
	return m_roambox.max_y;
}

float NPC::GetRoamboxMinX() const
{
	return m_roambox.min_x;
}

float NPC::GetRoamboxMinY() const
{
	return m_roambox.min_y;
}

float NPC::GetRoamboxDistance() const
{
	return m_roambox.distance;
}

float NPC::GetRoamboxDestinationX() const
{
	return m_roambox.dest_x;
}

float NPC::GetRoamboxDestinationY() const
{
	return m_roambox.dest_y;
}

float NPC::GetRoamboxDestinationZ() const
{
	return m_roambox.dest_z;
}

uint32 NPC::GetRoamboxDelay() const
{
	return m_roambox.delay;
}

uint32 NPC::GetRoamboxMinDelay() const
{
	return m_roambox.min_delay;
}

NPC::~NPC()
{
 FungalItemSource::NativeEvents::Revoke(*this);
 if(m_fire_gotonur_say_lifetime) m_fire_gotonur_say_lifetime->active_=false;
 FireRunActionSource::NativeRunHelperSource::ObserveActualDestruction(*this);
 FireRunActionSource::NativeRunTerminalSource::ObserveActualDestruction(*this);
	AI_Stop();

	if (proximity) {
		entity_list.RemoveProximity(GetID());
		safe_delete(proximity);
	}

	safe_delete(NPCTypedata_ours);

	LootItems::iterator cur, end;
	cur = m_loot_items.begin();
	end = m_loot_items.end();
	for (; cur != end; ++cur) {
		LootItem *item = *cur;
		safe_delete(item);
	}

	m_loot_items.clear();
	faction_list.clear();

	// Hand-in bucket. Freed via original_items, which owns every ItemInstance clone the NPC ever made
	// (items shares the same pointers - shallow copy - so freeing both would double-free).
	//
	// The normal paths already free these: ResetHandin() on an ordinary NPC after each trade,
	// ResetMultiQuest() on a multi-quest NPC when the quest completes or when it dies and hands
	// everything back. This is the backstop for the path none of them cover - a multi-quest NPC that
	// leaves play WITHOUT dying (a repop, or a zone shutting down) - which otherwise leaked every item
	// still banked on it.
	for (auto &i : m_hand_in.original_items) {
		safe_delete(i.item);
	}
	m_hand_in = {};

	safe_delete(reface_timer);
	safe_delete(swarmInfoPtr);
	safe_delete(qGlobals);
	UninitializeBuffSlots();
}

void NPC::SetTarget(Mob* mob) {
    // Check if the target is already set - return early
    if (mob == GetTarget())
        return;

    // Set attack timers based on whether we have a target
    if (mob) {
        SetAttackTimer();
    } else {
        ranged_timer.Disable();
        attack_timer.Disable();
        attack_dw_timer.Disable();
    }

    // Handle pet target locking if needed
    if (GetPetTargetLockID()) {
        TryDepopTargetLockedPets(mob);
    }

    // Identify owner if applicable
    Mob *owner = nullptr;
    if (IsPet() && IsPetOwnerClient()) {
        owner = GetOwner();
    } else if (IsCharmed()) {
        owner = GetOwner();
        if (owner && !owner->IsClient())
            owner = nullptr;
    }

    // Handle taunting and pet assistance
    if (owner && IsTaunting()) {
        for (auto pet : owner->GetAllPets()) {
            if (pet->CastToNPC()->IsTaunting()) { continue; }
            if (pet && pet->IsPetAssisting()) {
                pet->CastToNPC()->DoPetCommandAssistOnTarget(mob);
            }
        }

		for (auto swarm_member : owner->GetAllSwarmPets()) {
			if (swarm_member && swarm_member->IsPetAssisting()) {
				swarm_member->CastToNPC()->DoPetCommandAssistOnTarget(mob);
			}
		}
    }

    // Handle client focused pet updates
    if (owner && owner->focused_pet_id == GetID()) {
        auto client = owner->CastToClient();
        if (client->ClientVersionBit() & EQ::versions::maskUFAndLater) {
            auto app = new EQApplicationPacket(OP_PetHoTT, sizeof(ClientTarget_Struct));
            auto ct = (ClientTarget_Struct *)app->pBuffer;
            ct->new_target = mob ? mob->GetID() : 0;
            client->FastQueuePacket(&app);
        }
    }

    Mob::SetTarget(mob);
}

bool NPC::Process()
{
	if (p_depop)
	{
		Mob* owner = entity_list.GetMob(ownerid);
		if (owner)
		{
			ownerid = 0;
		}
		return false;
	}

	if(const auto fire_owned=FireRunActionSource::NativeRunHelperSource::ProcessActual(*this))return *fire_owned;
	if(const auto fire_chest=FireRunActionSource::NativeRunTerminalSource::ProcessActualChest(*this))return *fire_chest;

	if (IsStunned() && stunned_timer.Check()) {
		Mob::UnStun();
		spun_timer.Disable();
	}

	SpellProcess();
	if (GetSwarmInfo()) {
		if (swarm_timer.Check()) {
			DepopSwarmPets();
		} else {
			/*
			Mob* owner = entity_list.GetMob(GetSwarmOwner());
			if (owner && owner->IsClient()) {
				if (RuleB(Spells, SwarmPetFullAggro)) {
					std::vector<NPC*> eligible_npcs;
					for (const auto& npc_entity : entity_list.GetNPCList()) {
						NPC* npc = npc_entity.second;
						if (npc->IsOnHatelist(owner) && !IsOnHatelist(npc) && DistanceSquared(GetPosition(), npc->GetPosition()) <= RuleR(Aggro, PetAttackRange)) {
							AddToHateList(npc, 1, 1);
						}
					}
				}
			}
			*/
		}
	}

	if (m_scan_close_mobs_timer.Check()) {
		entity_list.ScanCloseMobs(this);
	}

	if (m_mob_check_moving_timer.Check()) {
		CheckScanCloseMobsMovingTimer();
	}

	if (hp_regen_per_second > 0 && hp_regen_per_second_timer.Check()) {
		if (GetHP() < GetMaxHP()) {
			SetHP(GetHP() + hp_regen_per_second);
		}
	}

	// zone state corpse creation timer
	if (RuleB(Zone, StateSavingOnShutdown)) {
		// shuts off the temporary spawn protected state of the NPC
		if (m_resumed_from_zone_suspend_shutoff_timer.Check()) {
			m_resumed_from_zone_suspend_shutoff_timer.Disable();
			SetResumedFromZoneSuspend(false);
		}
	}

	if (tic_timer.Check()) {
		if (m_clear_wearchange_cache_timer.Check()) {
			m_last_seen_wearchange.clear();
		}

		if (parse->HasQuestSub(GetNPCTypeID(), EVENT_TICK)) {
			parse->EventNPC(EVENT_TICK, this, nullptr, "", 0);
		}

		auto owner = GetOwner();
		if (!GetTarget() && owner && owner->IsClient()) {
			if (GetPetOrder() == eStandingPetOrder::SPO_Guard && !(IsHeld() || IsGHeld())) {
				std::vector<NPC*> npc_vector;
				for (const auto& npc_entity : entity_list.GetNPCList()) {
					bool match = false;
					for (const auto& pet_entity : owner->GetAllPets()) {
						if (pet_entity->GetTarget() == npc_entity.second) {
							match = true;
							break;
						}
					}
					if (!match && DistanceSquared(GetPosition(), npc_entity.second->GetPosition()) <= (RuleR(Aggro, PetAttackRange) / 4)) {
						npc_vector.push_back(npc_entity.second);
					}
				}

				std::random_device rd;
				std::mt19937 g(rd());
				std::shuffle(npc_vector.begin(), npc_vector.end(), g);

				for (const auto target : npc_vector) {
					if (!GetTarget() && target->IsOnHatelist(owner) && !IsOnHatelist(target)) {
						AddToHateList(target, 100, 0, true, false, false, SPELL_UNKNOWN, true);
						SetTarget(target);
						MessageString(Chat::PetResponse, PET_ATTACKING, GetCleanName(), target->GetCleanName());
					}
				}
			}
		}

		if (fast_tic_timer.Check()) {
			int buff_count = GetMaxTotalSlots();
			for (int buffs_i = 0; buffs_i < buff_count; ++buffs_i) {
				if (buffs[buffs_i].spellid >= UINT16_MAX) {
					continue;
				}

				if (buffs[buffs_i].ticsremaining > 0) {
					continue;
				}

				if (IsBardSong(buffs[buffs_i].spellid)) {
					continue;
				}

				if (buffs[buffs_i].expiration_timer.Check(false)) {
					LogSpells("Buff [{}] in slot [{}] has expired during fast tic. Fading", buffs[buffs_i].spellid, buffs_i);
					BuffFadeBySlot(buffs_i);
				}
			}
		}

		BuffProcess();

		if (currently_fleeing) {
			ProcessFlee();
		}

		int64 npc_sitting_regen_bonus = 0;
		int64 pet_regen_bonus = 0;
		int64 npc_regen = 0;
		int64 npc_hp_regen = GetNPCHPRegen();

		if (GetAppearance() == eaSitting) {
			npc_sitting_regen_bonus += 3;
		}

		int64 ooc_regen_calc = 0;
		if (ooc_regen > 0) { //should pull from Mob class
			ooc_regen_calc += GetMaxHP() * ooc_regen / 100;
		}

		/**
		 * Use max value between two values
		 */
		npc_regen = std::max(npc_hp_regen, ooc_regen_calc);

		if ((GetHP() < GetMaxHP()) && !IsPet()) {
			if (!IsEngaged()) {
				SetHP(GetHP() + npc_regen + npc_sitting_regen_bonus);
			}
			else {
				SetHP(GetHP() + npc_hp_regen);
			}
		}
		else if (GetHP() < GetMaxHP() && GetOwnerID() != 0) {
			if (!IsEngaged() && (GetOwner() && !GetOwner()->IsEngaged())) {
				if (ooc_regen > 0) {
					pet_regen_bonus = std::max(ooc_regen_calc, npc_hp_regen);
				}
				else {
					pet_regen_bonus = npc_hp_regen + (GetLevel() / 5);
				}

				SetHP(GetHP() + npc_sitting_regen_bonus + pet_regen_bonus);
			}
			else {
				SetHP(GetHP() + npc_hp_regen);
			}

		}
		else {
			SetHP(GetHP() + npc_hp_regen + npc_sitting_regen_bonus);
		}

		if (GetMana() < GetMaxMana()) {
			if (RuleB(NPC, UseMeditateBasedManaRegen)) {
				int64 npc_idle_mana_regen_bonus = 2;
				uint16 meditate_skill = GetSkill(EQ::skills::SkillMeditate);
				if (!IsEngaged() && meditate_skill > 0) {
					uint8 clevel = GetLevel();
					npc_idle_mana_regen_bonus =
						(((meditate_skill / 10) +
						(clevel - (clevel / 4))) / 4) + 4;
				}
				SetMana(GetMana() + mana_regen + npc_idle_mana_regen_bonus);
			}
			else {
				SetMana(GetMana() + mana_regen + npc_sitting_regen_bonus);
			}
		}

		SendHPUpdate();

		if (zone->adv_data && !p_depop) {
			ServerZoneAdventureDataReply_Struct *ds = (ServerZoneAdventureDataReply_Struct *) zone->adv_data;
			if (ds->type == Adventure_Rescue && ds->data_id == GetNPCTypeID()) {
				Mob *o = GetOwner();
				if (o && o->IsClient()) {
					float x_diff = ds->dest_x - GetX();
					float y_diff = ds->dest_y - GetY();
					float z_diff = ds->dest_z - GetZ();
					float dist   = ((x_diff * x_diff) + (y_diff * y_diff) + (z_diff * z_diff));
					if (dist < RuleR(Adventure, DistanceForRescueComplete)) {
						zone->DoAdventureCountIncrease();
						Say(
							"You don't know what this means to me. Thank you so much for finding and saving me from"
							" this wretched place. I'll find my way from here."
						);
						Depop();
					}
				}
			}
		}
	}

	/**
	 * Send HP updates when engaged
	 */
	if (send_hp_update_timer.Check(false) && IsEngaged()) {
		SendHPUpdate();
	}

	if (viral_timer.Check()) {
		VirusEffectProcess();
	}

	if(spellbonuses.GravityEffect == 1) {
		if(gravity_timer.Check())
			DoGravityEffect();
	}

	if(reface_timer->Check() && !IsEngaged() && IsPositionEqualWithinCertainZ(m_Position, m_GuardPoint, 5.0f)) {
		RotateTo(m_GuardPoint.w);
		reface_timer->Disable();
	}

	// needs to be done before mez and stun
	if (ForcedMovement)
		ProcessForcedMovement();

	if (IsMezzed())
		return true;

	if(IsStunned()) {
		if(spun_timer.Check())
			Spin();
		return true;
	}

	if (enraged_timer.Check()){
		ProcessEnrage();

		/* Don't keep running the check every second if we don't have enrage */
		if (!GetSpecialAbility(SpecialAbility::Enrage)) {
			enraged_timer.Disable();
		}
	}

	//Handle assists...
	if (assist_cap_timer.Check()) {
		if (NPCAssistCap() > 0)
			DelAssistCap();
		else
			assist_cap_timer.Disable();
	}

	if (assist_timer.Check() && IsEngaged() && !Charmed() && !HasAssistAggro() &&
	    NPCAssistCap() < RuleI(Combat, NPCAssistCap)) {
		// Some cases like flash of light used for aggro haven't set target
		if (!GetTarget()) {
			SetTarget(hate_list.GetMobWithMostHateOnList(this));
		}
		AIYellForHelp(this, GetTarget());
		if (NPCAssistCap() > 0 && !assist_cap_timer.Enabled())
			assist_cap_timer.Start(RuleI(Combat, NPCAssistCapTimer));
	}

	if(qGlobals)
	{
		if(qglobal_purge_timer.Check())
		{
			qGlobals->PurgeExpiredGlobals();
		}
	}

	if (bot_attack_flag_timer.Check()) {
		bot_attack_flag_timer.Disable();
		ClearBotAttackFlags();
	}

	AI_Process();

	return true;
}

uint32 NPC::CountLoot() {
	return(m_loot_items.size());
}

void NPC::UpdateEquipmentLight()
{
	m_Light.Type[EQ::lightsource::LightEquipment] = 0;
	m_Light.Level[EQ::lightsource::LightEquipment] = 0;

	for (int index = EQ::invslot::EQUIPMENT_BEGIN; index <= EQ::invslot::EQUIPMENT_END; ++index) {
		if (index == EQ::invslot::slotAmmo) { continue; }

		auto item = database.GetItem(equipment[index]);
		if (item == nullptr) { continue; }

		if (EQ::lightsource::IsLevelGreater(item->Light, m_Light.Type[EQ::lightsource::LightEquipment])) {
			m_Light.Type[EQ::lightsource::LightEquipment] = item->Light;
			m_Light.Level[EQ::lightsource::LightEquipment] = EQ::lightsource::TypeToLevel(m_Light.Type[EQ::lightsource::LightEquipment]);
		}
	}

	uint8 general_light_type = 0;
	for (auto iter = m_loot_items.begin(); iter != m_loot_items.end(); ++iter) {
		auto item = database.GetItem((*iter)->item_id);
		if (item == nullptr) { continue; }

		if (!item->IsClassCommon()) { continue; }
		if (item->Light < 9 || item->Light > 13) { continue; }

		if (EQ::lightsource::TypeToLevel(item->Light))
			general_light_type = item->Light;
	}

	if (EQ::lightsource::IsLevelGreater(general_light_type, m_Light.Type[EQ::lightsource::LightEquipment]))
		m_Light.Type[EQ::lightsource::LightEquipment] = general_light_type;

	m_Light.Level[EQ::lightsource::LightEquipment] = EQ::lightsource::TypeToLevel(m_Light.Type[EQ::lightsource::LightEquipment]);
}

void NPC::Depop(bool start_spawn_timer) {
	if (emoteid) {
		DoNPCEmote(EQ::constants::EmoteEventTypes::OnDespawn, emoteid);
	}

        entity_list.RemoveFromTargets(this, true);
        hate_list.RemoveEntFromHateList(this);

	parse->EventBotMercNPC(EVENT_DESPAWN, this, nullptr);

	if (parse->HasQuestSub(ZONE_CONTROLLER_NPC_ID, EVENT_DESPAWN_ZONE)) {
		DispatchZoneControllerEvent(EVENT_DESPAWN_ZONE, this, "", 0, nullptr);
	}

	if (parse->ZoneHasQuestSub(EVENT_DESPAWN_ZONE)) {
		std::vector<std::any> args = { this };
		parse->EventZone(EVENT_DESPAWN_ZONE, zone, "", 0, &args);
	}

	p_depop = true;
	if (respawn2) {
		if (start_spawn_timer) {
			respawn2->DeathReset();
		} else {
			respawn2->Depop();
		}
	}
}

bool NPC::SpawnZoneController()
{
	if (!RuleB(Zone, UseZoneController)) {
		return false;
	}

	auto npc_type = new NPCType;
	memset(npc_type, 0, sizeof(NPCType));

	strncpy(npc_type->name, "zone_controller", 60);
	npc_type->current_hp       = 2000000000;
	npc_type->max_hp           = 2000000000;
	npc_type->hp_regen         = 100000000;
	npc_type->race             = 240;
	npc_type->size             = .1;
	npc_type->gender           = 2;
	npc_type->class_           = 1;
	npc_type->deity            = 1;
	npc_type->level            = 200;
	npc_type->npc_id           = ZONE_CONTROLLER_NPC_ID;
	npc_type->loottable_id     = 0;
	npc_type->texture          = 3;
	npc_type->runspeed         = 0;
	npc_type->d_melee_texture1 = 0;
	npc_type->d_melee_texture2 = 0;
	npc_type->merchanttype     = 0;
	npc_type->bodytype         = 11;
	npc_type->skip_global_loot = true;

	if (RuleB(Zone, EnableZoneControllerGlobals)) {
		npc_type->qglobal = true;
	}

	npc_type->prim_melee_type = 28;
	npc_type->sec_melee_type  = 28;

	npc_type->findable  = 0;
	npc_type->trackable = 0;
	npc_type->untargetable = 1;

	strcpy(npc_type->special_abilities, "1,1,3000,50^12,1^14,1^16,1^18,1^19,1^20,1^21,1^22,1^23,1^24,1^25,1^26,1^32,1^33,1^35,1^46,1^47,1^48,1^49,1^50,1^52,1^53,1^54,1^55,1^56,1^57,1");

	glm::vec4 point;
	point.x = 30000;
	point.y = 10000;
	point.z = -10000;

	auto npc = new NPC(npc_type, nullptr, point, GravityBehavior::Flying);
	npc->GiveNPCTypeData(npc_type);

	entity_list.AddNPC(npc);

	return true;
}

void NPC::SpawnGridNodeNPC(const glm::vec4 &position, int32 grid_id, int32 grid_number, int32 zoffset) {
	auto npc_type = new NPCType;
	memset(npc_type, 0, sizeof(NPCType));

	std::string str_zoffset = Strings::NumberToWords(zoffset);
	std::string str_number = Strings::NumberToWords(grid_number);

	strcpy(npc_type->name, str_number.c_str());
	if (zoffset != 0) {
		strcat(npc_type->name, "(Stacked)");
	}

	npc_type->current_hp = 4000000;
	npc_type->max_hp = 4000000;
	npc_type->race = 2254;
	npc_type->gender = Gender::Neuter;
	npc_type->class_ = 9;
	npc_type->deity = 1;
	npc_type->level = 200;
	npc_type->npc_id = 0;
	npc_type->loottable_id = 0;
	npc_type->texture = 1;
	npc_type->light = 1;
	npc_type->size = 1;
	npc_type->runspeed = 0;
	npc_type->merchanttype = 1;
	npc_type->bodytype = 1;
	npc_type->show_name = true;
	npc_type->findable = true;
	strn0cpy(npc_type->special_abilities, "24,1^35,1", 512);

	auto node_position = glm::vec4(position.x, position.y, position.z, position.w);
	auto npc = new NPC(npc_type, nullptr, node_position, GravityBehavior::Flying);
	npc->name[strlen(npc->name) - 3] = (char) NULL;
	npc->GiveNPCTypeData(npc_type);
	npc->SetEntityVariable("grid_id", itoa(grid_id));
	entity_list.AddNPC(npc);
}

NPC * NPC::SpawnZonePointNodeNPC(std::string name, const glm::vec4 &position)
{
	auto npc_type = new NPCType;
	memset(npc_type, 0, sizeof(NPCType));

	char node_name[64];
	strn0cpy(node_name, name.c_str(), 64);

	strcpy(npc_type->name, entity_list.MakeNameUnique(node_name));

	npc_type->current_hp       = 4000000;
	npc_type->max_hp           = 4000000;
	npc_type->race             = 2254;
	npc_type->gender           = 2;
	npc_type->class_           = 9;
	npc_type->deity            = 1;
	npc_type->level            = 200;
	npc_type->npc_id           = 0;
	npc_type->loottable_id     = 0;
	npc_type->texture          = 1;
	npc_type->light            = 1;
	npc_type->size             = 5;
	npc_type->runspeed         = 0;
	npc_type->merchanttype     = 1;
	npc_type->bodytype         = 1;
	npc_type->show_name        = true;
	npc_type->findable         = true;

	strcpy(npc_type->special_abilities, "12,1^13,1^14,1^15,1^16,1^17,1^19,1^22,1^24,1^25,1^28,1^31,1^35,1^39,1^42,1");

	auto node_position = glm::vec4(position.x, position.y, position.z, position.w);
	auto npc           = new NPC(npc_type, nullptr, node_position, GravityBehavior::Flying);

	npc->name[strlen(npc->name)-3] = (char) NULL;

	npc->GiveNPCTypeData(npc_type);

	entity_list.AddNPC(npc);

	return npc;
}

NPC * NPC::SpawnNodeNPC(std::string name, std::string last_name, const glm::vec4 &position) {
	auto npc_type = new NPCType;
	memset(npc_type, 0, sizeof(NPCType));

	strncpy(npc_type->name, name.c_str(), 60);

	npc_type->current_hp       = 4000000;
	npc_type->max_hp           = 4000000;
	npc_type->race             = 127;
	npc_type->gender           = 0;
	npc_type->class_           = 9;
	npc_type->deity            = 1;
	npc_type->level            = 200;
	npc_type->npc_id           = 0;
	npc_type->loottable_id     = 0;
	npc_type->texture          = 1;
	npc_type->light            = 1;
	npc_type->size             = 3;
	npc_type->d_melee_texture1 = 1;
	npc_type->d_melee_texture2 = 1;
	npc_type->merchanttype     = 1;
	npc_type->bodytype         = 1;
	npc_type->show_name        = true;
	npc_type->findable         = true;
	npc_type->runspeed         = 1.25;

	strcpy(npc_type->special_abilities, "12,1^13,1^14,1^15,1^16,1^17,1^19,1^22,1^24,1^25,1^28,1^31,1^35,1^39,1^42,1");

	auto node_position = glm::vec4(position.x, position.y, position.z, position.w);
	auto npc           = new NPC(npc_type, nullptr, node_position, GravityBehavior::Flying);

	npc->name[strlen(npc->name) - 3] = (char) NULL;

	npc->GiveNPCTypeData(npc_type);

	entity_list.AddNPC(npc, true, true);

	return npc;
}

NPC* NPC::SpawnNPC(const char* spawncommand, const glm::vec4& position, Client* client) {
	if (spawncommand == 0 || spawncommand[0] == 0) {
		return 0;
	}
	else {
		Seperator sep(spawncommand);
		//Lets see if someone didn't fill out the whole #spawn function properly
		if (!sep.IsNumber(1)) {
			sprintf(sep.arg[1], "1");
		}

		if (!sep.IsNumber(2)) {
			sprintf(sep.arg[2], "1");
		}

		if (!sep.IsNumber(3)) {
			sprintf(sep.arg[3], "0");
		}

		if (Strings::ToInt(sep.arg[4]) > 2100000000 || Strings::ToInt(sep.arg[4]) <= 0) {
			sprintf(sep.arg[4], " ");
		}

		if (!strcmp(sep.arg[5], "-")) {
			sprintf(sep.arg[5], " ");
		}

		if (!sep.IsNumber(5)) {
			sprintf(sep.arg[5], " ");
		}

		if (!sep.IsNumber(6)) {
			sprintf(sep.arg[6], "1");
		}

		if (!sep.IsNumber(8)) {
			sprintf(sep.arg[8], "0");
		}

		if (!sep.IsNumber(9)) {
			sprintf(sep.arg[9], "0");
		}

		if (!sep.IsNumber(7)) {
			sprintf(sep.arg[7], "0");
		}

		if (!strcmp(sep.arg[4], "-")) {
			sprintf(sep.arg[4], " ");
		}

		if (!sep.IsNumber(10)) {    // bodytype
			sprintf(sep.arg[10], "0");
		}

		//Calc MaxHP if client neglected to enter it...
		if (sep.arg[4] && !sep.IsNumber(4)) {
			sprintf(sep.arg[4], "1");
		}

		// Autoselect NPC Gender
		if (sep.arg[5][0] == 0) {
			sprintf(sep.arg[5], "%i", (int) Mob::GetDefaultGender(Strings::ToInt(sep.arg[1])));
		}

		//Time to create the NPC!!
		auto npc_type = new NPCType;
		memset(npc_type, 0, sizeof(NPCType));

		strncpy(npc_type->name, sep.arg[0], 60);

		npc_type->current_hp       = Strings::ToInt(sep.arg[4]);
		npc_type->max_hp           = Strings::ToInt(sep.arg[4]);
		npc_type->race             = Strings::ToInt(sep.arg[1]);
		npc_type->gender           = Strings::ToInt(sep.arg[5]);
		npc_type->class_           = Strings::ToInt(sep.arg[6]);
		npc_type->deity            = 1;
		npc_type->level            = Strings::ToInt(sep.arg[2]);
		npc_type->npc_id           = 0;
		npc_type->loottable_id     = 0;
		npc_type->texture          = Strings::ToInt(sep.arg[3]);
		npc_type->light            = 0;
		npc_type->runspeed         = 1.25f;
		npc_type->d_melee_texture1 = Strings::ToUnsignedInt(sep.arg[7]);
		npc_type->d_melee_texture2 = Strings::ToUnsignedInt(sep.arg[8]);
		npc_type->merchanttype     = Strings::ToInt(sep.arg[9]);
		npc_type->bodytype         = Strings::ToInt(sep.arg[10]);

		npc_type->STR = 0;
		npc_type->STA = 0;
		npc_type->DEX = 0;
		npc_type->AGI = 0;
		npc_type->INT = 0;
		npc_type->WIS = 0;
		npc_type->CHA = 0;

		npc_type->attack_delay = 3000;

		npc_type->prim_melee_type = static_cast<uint8>(EQ::skills::SkillHandtoHand);
		npc_type->sec_melee_type  = static_cast<uint8>(EQ::skills::SkillHandtoHand);

		auto npc = new NPC(npc_type, nullptr, position, GravityBehavior::Water);
		npc->GiveNPCTypeData(npc_type);

		entity_list.AddNPC(npc);

		if (client) {
			// Notify client of spawn data
			client->Message(Chat::White, fmt::format("Name | {}", npc->name).c_str());
			client->Message(Chat::White, fmt::format("Level | {}", npc->level).c_str());
			client->Message(Chat::White, fmt::format("Health | {}", npc->max_hp).c_str());
			client->Message(Chat::White, fmt::format("Race | {} ({})", GetRaceIDName(npc->race), npc->race).c_str());
			client->Message(Chat::White, fmt::format("Class | {} ({})", GetClassIDName(npc->class_), npc->class_).c_str());
			client->Message(Chat::White, fmt::format("Gender | {} ({})", GetGenderName(npc->gender), npc->gender).c_str());
			client->Message(Chat::White, fmt::format("Texture | {}", npc->texture).c_str());

			if (npc->d_melee_texture1 || npc->d_melee_texture2) {
				client->Message(
					Chat::White,
					fmt::format(
						"Weapon Item Number | Primary: {} Secondary: {}",
						npc->d_melee_texture1,
						npc->d_melee_texture2
					).c_str()
				);
			}

			if (npc->MerchantType) {
				client->Message(Chat::White, fmt::format("Merchant ID | {}", npc->MerchantType).c_str());
			}

			if (npc->bodytype) {
				client->Message(
					Chat::White,
					fmt::format(
						"Body Type | {} ({})",
						BodyType::GetName(npc->bodytype),
						npc->bodytype
					).c_str()
				);
			}

			client->Message(Chat::White, "New NPC spawned!");
		}

		return npc;
	}
}

uint32 ZoneDatabase::CreateNewNPCCommand(
	const std::string& zone,
	uint32 instance_version,
	Client* c,
	NPC* n,
	uint32 extra
)
{
	auto e = NpcTypesRepository::NewEntity();

	e.id              = NpcTypesRepository::GetOpenIDInZoneRange(*this, c->GetZoneID());
	e.name            = Strings::RemoveNumbers(n->GetName());
	e.level           = n->GetLevel();
	e.race            = n->GetRace();
	e.class_          = n->GetClass();
	e.hp              = n->GetMaxHP();
	e.mana            = n->GetMaxMana();
	e.gender          = n->GetGender();
	e.texture         = n->GetTexture();
	e.helmtexture     = n->GetHelmTexture();
	e.size            = n->GetSize();
	e.loottable_id    = n->GetLoottableID();
	e.merchant_id     = n->MerchantType;
	e.runspeed        = n->GetRunspeed();
	e.walkspeed       = n->GetWalkspeed();
	e.prim_melee_type = n->GetPrimSkill();
	e.sec_melee_type  = n->GetSecSkill();

	e.bodytype        = n->GetBodyType();
	e.npc_faction_id  = n->GetNPCFactionID();
	e.aggroradius     = n->GetAggroRange();
	e.assistradius    = n->GetAssistRange();

	e.AC              = n->GetAC();
	e.ATK             = n->GetATK();
	e.STR             = n->GetSTR();
	e.STA             = n->GetSTA();
	e.AGI             = n->GetAGI();
	e.DEX             = n->GetDEX();
	e.WIS             = n->GetWIS();
	e._INT            = n->GetINT();
	e.CHA             = n->GetCHA();

	e.PR              = n->GetPR();
	e.MR              = n->GetMR();
	e.DR              = n->GetDR();
	e.FR              = n->GetFR();
	e.CR              = n->GetCR();
	e.Corrup          = n->GetCorrup();
	e.PhR             = n->GetPhR();

	e.Accuracy        = n->GetAccuracyRating();
	e.slow_mitigation = n->GetSlowMitigation();
	e.mindmg          = n->GetMinDMG();
	e.maxdmg          = n->GetMaxDMG();
	e.hp_regen_rate   = n->GetHPRegen();
	e.hp_regen_per_second = n->GetHPRegenPerSecond();
	//e.attack_delay    = n->GetAttackDelay(); // Attack delay isn't copying correctly, 3000 becomes 18,400 in the copied NPC?
	e.spellscale      = n->GetSpellScale();
	e.healscale       = n->GetHealScale();
	e.Avoidance       = n->GetAvoidanceRating();
	e.heroic_strikethrough = n->GetHeroicStrikethrough();

	e.see_hide             = n->SeeHide();
	e.see_improved_hide    = n->SeeImprovedHide();
	e.see_invis            = n->SeeInvisible();
	e.see_invis_undead     = n->SeeInvisibleUndead();
	e.npc_tint_id          = n->GetNpcTintId();


	e = NpcTypesRepository::InsertOne(*this, e);

	if (!e.id) {
		return false;
	}

	auto sg = SpawngroupRepository::NewEntity();

	sg.name = fmt::format(
		"{}_{}_{}",
		zone,
		Strings::Escape(n->GetName()),
		Timer::GetCurrentTime()
	);

	sg = SpawngroupRepository::InsertOne(*this, sg);

	if (!sg.id) {
		return false;
	}

	n->SetSpawnGroupId(sg.id);
	n->SetNPCTypeID(e.id);

	auto s2 = Spawn2Repository::NewEntity();

	s2.zone         = zone;
	s2.version      = instance_version;
	s2.x            = n->GetX();
	s2.y            = n->GetY();
	s2.z            = n->GetZ();
	s2.respawntime  = extra > 0 ? extra : 1200;
	s2.heading      = n->GetHeading();
	s2.spawngroupID = sg.id;

	s2 = Spawn2Repository::InsertOne(*this, s2);

	if (!s2.id) {
		return false;
	}

	auto se = SpawnentryRepository::NewEntity();

	se.spawngroupID = sg.id;
	se.npcID        = e.id;
	se.chance       = 100;

	se = SpawnentryRepository::InsertOne(*this, se);

	if (!se.spawngroupID) {
		return false;
	}

	return true;
}

uint32 ZoneDatabase::AddNewNPCSpawnGroupCommand(
	const std::string& zone,
	uint32 instance_version,
	Client* c,
	NPC* n,
	uint32 in_respawn_time
)
{
	auto sg = SpawngroupRepository::InsertOne(
		*this,
		SpawngroupRepository::Spawngroup{
			.name = fmt::format(
				"{}_{}_{}",
				zone,
				Strings::Escape(n->GetName()),
				Timer::GetCurrentTime()
			)
		}
	);

	if (!sg.id) {
		return 0;
	}

	uint32 respawn_time = 1200;
	uint32 spawn_id     = 0;

	if (in_respawn_time) {
		respawn_time = in_respawn_time;
	} else if (n->respawn2 && n->respawn2->RespawnTimer()) {
		respawn_time = n->respawn2->RespawnTimer();
	}

	auto s2 = Spawn2Repository::NewEntity();

	s2.zone         = zone;
	s2.version      = instance_version;
	s2.x            = n->GetX();
	s2.y            = n->GetY();
	s2.z            = n->GetZ();
	s2.heading      = n->GetHeading();
	s2.respawntime  = respawn_time;
	s2.spawngroupID = sg.id;

	s2 = Spawn2Repository::InsertOne(*this, s2);

	if (!s2.id) {
		return 0;
	}

	auto se = SpawnentryRepository::NewEntity();

	se.spawngroupID = sg.id;
	se.npcID        = n->GetNPCTypeID();
	se.chance       = 100;

	se = SpawnentryRepository::InsertOne(*this, se);

	if (!se.spawngroupID) {
		return 0;
	}

	return s2.id;
}

uint32 ZoneDatabase::UpdateNPCTypeAppearance(Client* c, NPC* n)
{
	auto e = NpcTypesRepository::FindOne(*this, n->GetNPCTypeID());

	e.name         = Strings::RemoveNumbers(n->GetName());
	e.level        = n->GetLevel();
	e.race         = n->GetRace();
	e.class_       = n->GetClass();
	e.hp           = n->GetMaxHP();
	e.gender       = n->GetGender();
	e.texture      = n->GetTexture();
	e.helmtexture  = n->GetHelmTexture();
	e.size         = n->GetSize();
	e.loottable_id = n->GetLoottableID();
	e.merchant_id  = n->MerchantType;
	e.face         = n->GetLuclinFace();
	e.npc_tint_id  = n->GetNpcTintId();

	const int updated = NpcTypesRepository::UpdateOne(*this, e);

	return updated;
}

uint32 ZoneDatabase::DeleteSpawnLeaveInNPCTypeTable(const std::string& zone, Client* c, NPC* n, uint32 remove_spawngroup_id)
{
	if (!n->respawn2) {
		return 0;
	}

	const auto& l = Spawn2Repository::GetWhere(
		*this,
		fmt::format(
			"`id` = {} AND `zone` = '{}' AND `spawngroupID` = {}",
			n->respawn2->GetID(),
			zone,
			n->GetSpawnGroupId()
		)
	);

	if (l.empty()) {
		return 0;
	}

	auto e = l.front();

	if (!Spawn2Repository::DeleteOne(*this, e.id)) {
		return 0;
	}

	if (remove_spawngroup_id > 0) {
		if (!SpawngroupRepository::DeleteOne(*this, e.spawngroupID)) {
			return 0;
		}

		if (!SpawnentryRepository::DeleteOne(*this, e.spawngroupID)) {
			return 0;
		}
	}

	return 1;
}

uint32 ZoneDatabase::DeleteSpawnRemoveFromNPCTypeTable(
	const std::string& zone,
	uint32 instance_version,
	Client* c,
	NPC* n
)
{
	const auto& l = Spawn2Repository::GetWhere(
		*this,
		fmt::format(
			"`zone` = '{}' AND (`version` = {} OR `version` = -1) AND `spawngroupID` = {}",
			zone,
			instance_version,
			n->GetSpawnGroupId()
		)
	);

	if (l.empty()) {
		return 0;
	}

	auto e = l.front();

	if (!Spawn2Repository::DeleteOne(*this, e.id)) {
		return 0;
	}

	if (!SpawngroupRepository::DeleteOne(*this, e.spawngroupID)) {
		return 0;
	}

	if (!SpawnentryRepository::DeleteOne(*this, e.spawngroupID)) {
		return 0;
	}

	if (!NpcTypesRepository::DeleteOne(*this, n->GetNPCTypeID())) {
		return 0;
	}

	return 1;
}

uint32 ZoneDatabase::AddSpawnFromSpawnGroup(
	const std::string& zone,
	uint32 instance_version,
	Client* c,
	NPC* n,
	uint32 extra
)
{
	auto e = Spawn2Repository::NewEntity();

	e.zone         = zone;
	e.version      = instance_version;
	e.x            = c->GetX();
	e.y            = c->GetY();
	e.z            = c->GetZ();
	e.heading      = c->GetHeading();
	e.respawntime  = extra > 0 ? extra : 1200;
	e.spawngroupID = n->GetSpawnGroupId();

	e = Spawn2Repository::InsertOne(*this, e);

	if (!e.id) {
		return 0;
	}

	return 1;
}

uint32 ZoneDatabase::AddNPCTypes(
	const std::string& zone,
	uint32 instance_version,
	Client* c,
	NPC* n,
	uint32 spawngroup_id
)
{
	auto e = NpcTypesRepository::NewEntity();

	e.name            = Strings::RemoveNumbers(n->GetName());
	e.level           = n->GetLevel();
	e.race            = n->GetRace();
	e.class_          = n->GetClass();
	e.hp              = n->GetMaxHP();
	e.gender          = n->GetGender();
	e.texture         = n->GetTexture();
	e.helmtexture     = n->GetHelmTexture();
	e.size            = n->GetSize();
	e.loottable_id    = n->GetLoottableID();
	e.merchant_id     = n->MerchantType;
	e.face            = n->GetLuclinFace();
	e.runspeed        = n->GetRunspeed();
	e.prim_melee_type = static_cast<uint8_t>(EQ::skills::SkillHandtoHand);
	e.sec_melee_type  = static_cast<uint8_t>(EQ::skills::SkillHandtoHand);
	e.npc_tint_id     = n->GetNpcTintId();

	e = NpcTypesRepository::InsertOne(*this, e);

	if (!e.id) {
		return 0;
	}

	if (c) {
		c->Message(
			Chat::White,
			fmt::format(
				"NPC Created | ID: {} Name: {}",
				e.id,
				e.name
			).c_str()
		);
	}

	return 1;
}

uint32 ZoneDatabase::NPCSpawnDB(
	uint8 command,
	const std::string& zone,
	uint32 instance_version,
	Client *c,
	NPC* n,
	uint32 extra
)
{
	switch (command) {
		case NPCSpawnTypes::CreateNewSpawn: {
			return CreateNewNPCCommand(zone, instance_version, c, n, extra);
		}
		case NPCSpawnTypes::AddNewSpawngroup: {
			return AddNewNPCSpawnGroupCommand(zone, instance_version, c, n, extra);
		}
		case NPCSpawnTypes::UpdateAppearance: {
			return UpdateNPCTypeAppearance(c, n);
		}
		case NPCSpawnTypes::RemoveSpawn: {
			return DeleteSpawnLeaveInNPCTypeTable(zone, c, n, extra);
		}
		case NPCSpawnTypes::DeleteSpawn: {
			return DeleteSpawnRemoveFromNPCTypeTable(zone, instance_version, c, n);
		}
		case NPCSpawnTypes::AddSpawnFromSpawngroup: {
			return AddSpawnFromSpawnGroup(zone, instance_version, c, n, extra);
		}
		case NPCSpawnTypes::CreateNewNPC: {
			return AddNPCTypes(zone, instance_version, c, n, extra);
		}
	}

	return false;
}

uint32 NPC::GetEquipmentMaterial(uint8 material_slot) const
{
	const uint32 texture_profile_material = GetTextureProfileMaterial(material_slot);

	Log(Logs::Detail, Logs::MobAppearance, "[%s] material_slot: %u",
		clean_name,
		material_slot
	);

	if (texture_profile_material) {
		return texture_profile_material;
	}

	if (material_slot >= EQ::textures::materialCount) {
		return 0;
	}

	int16 invslot = EQ::InventoryProfile::CalcSlotFromMaterial(material_slot);
	if (invslot == INVALID_INDEX) {
		return 0;
	}

	if (equipment[invslot] == 0) {
		switch (material_slot) {
			case EQ::textures::armorHead:
				return helmtexture;
			case EQ::textures::armorChest:
				return texture;
			case EQ::textures::armorArms:
				return armtexture;
			case EQ::textures::armorWrist:
				return bracertexture;
			case EQ::textures::armorHands:
				return handtexture;
			case EQ::textures::armorLegs:
				return legtexture;
			case EQ::textures::armorFeet:
				return feettexture;
			case EQ::textures::weaponPrimary:
				return d_melee_texture1;
			case EQ::textures::weaponSecondary:
				return d_melee_texture2;
			default:
				//they have nothing in the slot, and its not a special slot... they get nothing.
				return 0;
		}
	}

	//they have some loot item in this slot, pass it up to the default handler
	return Mob::GetEquipmentMaterial(material_slot);
}

uint32 NPC::GetMaxDamage(uint8 tlevel)
{
	uint64 dmg = 0;
	if (tlevel < 40)
		dmg = tlevel*2+2;
	else if (tlevel < 50)
		dmg = level*25/10+2;
	else if (tlevel < 60)
		dmg = (tlevel*3+2)+((tlevel-50)*30);
	else
		dmg = (tlevel*3+2)+((tlevel-50)*35);
	return dmg;
}

void NPC::RemoveItemByPercent(float percent, int min_delete, int max_delete) {
    percent = std::max(0.0f, std::min(1.0f, percent));

    std::vector<LootItem*> items;
    items.reserve(m_loot_items.size());
    for (LootItem* ptr : m_loot_items) {
        if (ptr && ptr->item_id)
            items.push_back(ptr);
    }

    if (items.empty() || percent <= 0.0f)
        return;

    for (size_t i = items.size() - 1; i > 0; --i) {
        int j = zone->random.Int(0, static_cast<int>(i));
        std::swap(items[i], items[j]);
    }

    size_t total  = items.size();
    size_t target = static_cast<size_t>(std::floor(total * percent));
    if (percent > 0.0f && target < static_cast<size_t>(min_delete))
        target = static_cast<size_t>(min_delete);
    if (max_delete >= 0 && target > static_cast<size_t>(max_delete))
        target = static_cast<size_t>(max_delete);
    if (target > total)
        target = total;

    size_t removed = 0;
    for (auto ptr : items) {
        if (removed >= target)
            break;

        uint32_t item_id = ptr->item_id;

        for (auto cur = m_loot_items.begin(); cur != m_loot_items.end(); ++cur) {
            LootItem* citem = *cur;
            if (citem->item_id == item_id) {
                RemoveItem(item_id);
                ++removed;
                break;
            }
        }
    }
}

void NPC::PickPocket(Client* thief)
{
	thief->CheckIncreaseSkill(EQ::skills::SkillPickPockets, nullptr, 5);

	//make sure were allowed to target them:
	int over_level = GetLevel();
	if(over_level > (thief->GetLevel() + THIEF_PICKPOCKET_OVER)) {
		thief->Message(Chat::Red, "You are too inexperienced to pick pocket this target");
		thief->SendPickPocketResponse(this, 0, PickPocketFailed);
		//should we check aggro
		return;
	}

	if(zone->random.Roll(5)) {
		if (zone->CanDoCombat())
			AddToHateList(thief, 50);
		Say("Stop thief!");
		thief->Message(Chat::Red, "You are noticed trying to steal!");
		thief->SendPickPocketResponse(this, 0, PickPocketFailed);
		return;
	}

	int steal_skill = thief->GetSkill(EQ::skills::SkillPickPockets);
	int steal_chance = steal_skill * 100 / (5 * over_level + 5);

	// Determine whether to steal money or an item.
	uint32 money[6] = {0, ((steal_skill >= 125) ? (GetPlatinum()) : (0)), ((steal_skill >= 60) ? (GetGold()) : (0)), GetSilver(),
					   GetCopper(), 0 };
	bool has_coin = ((money[PickPocketPlatinum] | money[PickPocketGold] | money[PickPocketSilver] | money[PickPocketCopper]) != 0);
	bool steal_item = (steal_skill >= steal_chance && (zone->random.Roll(50) || !has_coin));

	// still needs to have FindFreeSlot vs PutItemInInventory issue worked out
	while (steal_item) {
		std::vector<std::pair<const EQ::ItemData*, uint16>> loot_selection; // <const ItemData*, charges>
		for (auto item_iter : m_loot_items) {
			if (!item_iter || !item_iter->item_id)
				continue;

			auto item_test = database.GetItem(item_iter->item_id);
			if (item_test->Magic || !item_test->NoDrop || item_test->IsClassBag() || thief->CheckLoreConflict(item_test) || item_iter->equip_slot != EQ::invslot::SLOT_INVALID)
				continue;

			loot_selection.emplace_back(std::make_pair(item_test, ((item_test->Stackable) ? (1) : (item_iter->charges))));
		}

		if (loot_selection.empty()) {
			steal_item = false;
			break;
		}

		int random = zone->random.Int(0, (loot_selection.size() - 1));
		uint16 slot_id = thief->GetInv().FindFreeSlot(false, true, (loot_selection[random].first->Size), (loot_selection[random].first->ItemType == EQ::item::ItemTypeArrow));
		if (slot_id == INVALID_INDEX) {
			steal_item = false;
			break;
		}

		auto item_inst = database.CreateItem(loot_selection[random].first, loot_selection[random].second);
		if (item_inst == nullptr) {
			steal_item = false;
			break;
		}

		// Successful item pickpocket
		if (item_inst->IsStackable() && RuleB(Character, UseStackablePickPocketing)) {
			if (!thief->TryStacking(item_inst, ItemPacketTrade, false, false)) {
				thief->PutItemInInventory(slot_id, *item_inst);
				thief->SendItemPacket(slot_id, item_inst, ItemPacketTrade);
			}
		}
		else {
			thief->PutItemInInventory(slot_id, *item_inst);
			thief->SendItemPacket(slot_id, item_inst, ItemPacketTrade);
		}
		RemoveItem(item_inst->GetID());
		thief->SendPickPocketResponse(this, 0, PickPocketItem, item_inst->GetItem());
		safe_delete(item_inst);

		return;
	}

	while (!steal_item && has_coin) {
		uint32 coin_amount = zone->random.Int(1, (steal_skill / 25) + 1);

		int coin_type = PickPocketPlatinum;
		while (coin_type <= PickPocketCopper) {
			if (money[coin_type]) {
				if (coin_amount > money[coin_type])
					coin_amount = money[coin_type];
				break;
			}
			++coin_type;
		}
		if (coin_type > PickPocketCopper)
			break;

		memset(money, 0, (sizeof(int) * 6));
		money[coin_type] = coin_amount;

		if (zone->random.Roll(steal_chance)) { // Successful coin pickpocket
			switch (coin_type) {
			case PickPocketPlatinum:
				SetPlatinum(GetPlatinum() - coin_amount);
				break;
			case PickPocketGold:
				SetGold(GetGold() - coin_amount);
				break;
			case PickPocketSilver:
				SetSilver(GetSilver() - coin_amount);
				break;
			case PickPocketCopper:
				SetCopper(GetCopper() - coin_amount);
				break;
			default: // has_coin..but, doesn't have coin?
				thief->SendPickPocketResponse(this, 0, PickPocketFailed);
				return;
			}

			thief->AddMoneyToPP(money[PickPocketCopper], money[PickPocketSilver], money[PickPocketGold], money[PickPocketPlatinum], false);
			thief->SendPickPocketResponse(this, coin_amount, coin_type);
			return;
		}

		thief->SendPickPocketResponse(this, 0, PickPocketFailed);
		return;
	}

	thief->Message(Chat::White, "This target's pockets are empty");
	thief->SendPickPocketResponse(this, 0, PickPocketFailed);
}

void NPC::Disarm(Client* client, int chance) {
	// disarm primary if available, otherwise disarm secondary
	const EQ::ItemData* weapon = NULL;
	uint8 eslot = 0xFF;
	if (equipment[EQ::invslot::slotPrimary] != 0)
		eslot = EQ::invslot::slotPrimary;
	else if (equipment[EQ::invslot::slotSecondary] != 0)
		eslot = EQ::invslot::slotSecondary;
	if (eslot != 0xFF) {
		if (zone->random.Int(0, 1000) <= chance) {
			weapon = database.GetItem(equipment[eslot]);
			if (weapon) {
				if (!weapon->Magic && weapon->NoDrop != 0) {
					int16               charges = -1;
					LootItems::iterator cur, end;
					cur = m_loot_items.begin();
					end = m_loot_items.end();
					// Get charges for the item in the loot table
					for (; cur != end; cur++) {
						LootItem * citem = *cur;
						if (citem->item_id == weapon->ID) {
							charges = citem->charges;
							break;
						}
					}
					EQ::ItemInstance *inst = NULL;
					inst = database.CreateItem(weapon->ID, charges);
					// Remove item from loot table
					RemoveItem(weapon->ID);
					CalcBonuses();
					if (inst) {
						// Custom:LootSystem 1-5 with a loot-window client: the disarmed weapon
						// becomes a pending /nmsloot offer. Native cursor delivery otherwise.
						if (!NmsLootOfferGrantGain(client, weapon->ID, charges, "Disarm")) {
							client->PushItemOnCursor(*inst, true);
						}
						safe_delete(inst);
					}

					/*
					if (inst) {
						// create a ground item
						Object* object = new Object(inst, GetX(), GetY(), GetZ(), 0.0f, 300000);
						entity_list.AddObject(object, true);
						object->StartDecay();
						safe_delete(inst);
					}
					*/
				}
			}
			// Update Appearance
			equipment[eslot] = 0;
			int matslot = eslot == EQ::invslot::slotPrimary ? EQ::textures::weaponPrimary : EQ::textures::weaponSecondary;
			if (matslot != -1)
				SendWearChange(matslot);
			if ((CastToMob()->GetBodyType() == BodyType::Humanoid || CastToMob()->GetBodyType() == BodyType::Summoned) && eslot == EQ::invslot::slotPrimary)
				Say("Ahh! My weapon!");
			client->MessageString(Chat::Skills, DISARM_SUCCESS, GetCleanName());
			if (chance != 1000)
				client->CheckIncreaseSkill(EQ::skills::SkillDisarm, nullptr, 4);
			return;
		}
		client->MessageString(Chat::Skills, DISARM_FAILED);
		if (chance != 1000)
			client->CheckIncreaseSkill(EQ::skills::SkillDisarm, nullptr, 2);
		return;
	}
	client->MessageString(Chat::Skills, DISARM_FAILED);
}

void Mob::NPCSpecialAttacks(const char* parse, int permtag, bool reset, bool remove) {
	if(reset)
	{
		ClearSpecialAbilities();
	}

	const char* orig_parse = parse;
	while (*parse)
	{
		switch(*parse)
		{
			case 'E':
				SetSpecialAbility(SpecialAbility::Enrage, remove ? 0 : 1);
				break;
			case 'F':
				SetSpecialAbility(SpecialAbility::Flurry, remove ? 0 : 1);
				break;
			case 'R':
				SetSpecialAbility(SpecialAbility::Rampage, remove ? 0 : 1);
				break;
			case 'r':
				SetSpecialAbility(SpecialAbility::AreaRampage, remove ? 0 : 1);
				break;
			case 'S':
				if(remove) {
					SetSpecialAbility(SpecialAbility::Summon, 0);
					StopSpecialAbilityTimer(SpecialAbility::Summon);
				} else {
					SetSpecialAbility(SpecialAbility::Summon, 1);
				}
			break;
			case 'T':
				SetSpecialAbility(SpecialAbility::TripleAttack, remove ? 0 : 1);
				break;
			case 'Q':
				//quad requires triple to work properly
				if(remove) {
					SetSpecialAbility(SpecialAbility::QuadrupleAttack, 0);
				} else {
					SetSpecialAbility(SpecialAbility::TripleAttack, 1);
					SetSpecialAbility(SpecialAbility::QuadrupleAttack, 1);
					}
				break;
			case 'b':
				SetSpecialAbility(SpecialAbility::BaneAttack, remove ? 0 : 1);
				break;
			case 'm':
				SetSpecialAbility(SpecialAbility::MagicalAttack, remove ? 0 : 1);
				break;
			case 'U':
				SetSpecialAbility(SpecialAbility::SlowImmunity, remove ? 0 : 1);
				break;
			case 'M':
				SetSpecialAbility(SpecialAbility::MesmerizeImmunity, remove ? 0 : 1);
				break;
			case 'C':
				SetSpecialAbility(SpecialAbility::CharmImmunity, remove ? 0 : 1);
				break;
			case 'N':
				SetSpecialAbility(SpecialAbility::StunImmunity, remove ? 0 : 1);
				break;
			case 'I':
				SetSpecialAbility(SpecialAbility::SnareImmunity, remove ? 0 : 1);
				break;
			case 'D':
				SetSpecialAbility(SpecialAbility::FearImmunity, remove ? 0 : 1);
				break;
			case 'K':
				SetSpecialAbility(SpecialAbility::DispellImmunity, remove ? 0 : 1);
				break;
			case 'A':
				SetSpecialAbility(SpecialAbility::MeleeImmunity, remove ? 0 : 1);
				break;
			case 'B':
				SetSpecialAbility(SpecialAbility::MagicImmunity, remove ? 0 : 1);
				break;
			case 'f':
				SetSpecialAbility(SpecialAbility::FleeingImmunity, remove ? 0 : 1);
				break;
			case 'O':
				SetSpecialAbility(SpecialAbility::MeleeImmunityExceptBane, remove ? 0 : 1);
				break;
			case 'W':
				SetSpecialAbility(SpecialAbility::MeleeImmunityExceptMagical, remove ? 0 : 1);
				break;
			case 'H':
				SetSpecialAbility(SpecialAbility::AggroImmunity, remove ? 0 : 1);
				break;
			case 'G':
				SetSpecialAbility(SpecialAbility::BeingAggroImmunity, remove ? 0 : 1);
				break;
			case 'g':
				SetSpecialAbility(SpecialAbility::CastingFromRangeImmunity, remove ? 0 : 1);
				break;
			case 'd':
				SetSpecialAbility(SpecialAbility::FeignDeathImmunity, remove ? 0 : 1);
				break;
			case 'Y':
				SetSpecialAbility(SpecialAbility::RangedAttack, remove ? 0 : 1);
				break;
			case 'L':
				SetSpecialAbility(SpecialAbility::DualWield, remove ? 0 : 1);
				break;
			case 't':
				SetSpecialAbility(SpecialAbility::TunnelVision, remove ? 0 : 1);
				break;
			case 'n':
				SetSpecialAbility(SpecialAbility::NoBuffHealFriends, remove ? 0 : 1);
				break;
			case 'p':
				SetSpecialAbility(SpecialAbility::PacifyImmunity, remove ? 0 : 1);
				break;
			case 'J':
				SetSpecialAbility(SpecialAbility::Leash, remove ? 0 : 1);
				break;
			case 'j':
				SetSpecialAbility(SpecialAbility::Tether, remove ? 0 : 1);
				break;
			case 'o':
				SetSpecialAbility(SpecialAbility::DestructibleObject, remove ? 0 : 1);
				SetDestructibleObject(remove ? true : false);
				break;
			case 'Z':
				SetSpecialAbility(SpecialAbility::HarmFromClientImmunity, remove ? 0 : 1);
				break;
			case 'i':
				SetSpecialAbility(SpecialAbility::TauntImmunity, remove ? 0 : 1);
				break;
			case 'e':
				SetSpecialAbility(SpecialAbility::AlwaysFlee, remove ? 0 : 1);
				break;
			case 'h':
				SetSpecialAbility(SpecialAbility::FleePercent, remove ? 0 : 1);
				break;

			default:
				break;
		}
		parse++;
	}

	if(permtag == 1 && GetNPCTypeID() > 0)
	{
		if(content_db.SetSpecialAttkFlag(GetNPCTypeID(), orig_parse))
		{
			LogInfo("NPCTypeID: [{}] flagged to [{}] for Special Attacks.\n",GetNPCTypeID(),orig_parse);
		}
	}
}

bool Mob::HasNPCSpecialAtk(const char* parse) {

	bool HasAllAttacks = true;

	while (*parse && HasAllAttacks == true)
	{
		switch(*parse)
		{
			case 'E':
				if (!GetSpecialAbility(SpecialAbility::Enrage))
					HasAllAttacks = false;
				break;
			case 'F':
				if (!GetSpecialAbility(SpecialAbility::Flurry))
					HasAllAttacks = false;
				break;
			case 'R':
				if (!GetSpecialAbility(SpecialAbility::Rampage))
					HasAllAttacks = false;
				break;
			case 'r':
				if (!GetSpecialAbility(SpecialAbility::AreaRampage))
					HasAllAttacks = false;
				break;
			case 'S':
				if (!GetSpecialAbility(SpecialAbility::Summon))
					HasAllAttacks = false;
				break;
			case 'T':
				if (!GetSpecialAbility(SpecialAbility::TripleAttack))
					HasAllAttacks = false;
				break;
			case 'Q':
				if (!GetSpecialAbility(SpecialAbility::QuadrupleAttack))
					HasAllAttacks = false;
				break;
			case 'b':
				if (!GetSpecialAbility(SpecialAbility::BaneAttack))
					HasAllAttacks = false;
				break;
			case 'm':
				if (!GetSpecialAbility(SpecialAbility::MagicalAttack))
					HasAllAttacks = false;
				break;
			case 'U':
				if (!GetSpecialAbility(SpecialAbility::SlowImmunity))
					HasAllAttacks = false;
				break;
			case 'M':
				if (!GetSpecialAbility(SpecialAbility::MesmerizeImmunity))
					HasAllAttacks = false;
				break;
			case 'C':
				if (!GetSpecialAbility(SpecialAbility::CharmImmunity))
					HasAllAttacks = false;
				break;
			case 'N':
				if (!GetSpecialAbility(SpecialAbility::StunImmunity))
					HasAllAttacks = false;
				break;
			case 'I':
				if (!GetSpecialAbility(SpecialAbility::SnareImmunity))
					HasAllAttacks = false;
				break;
			case 'D':
				if (!GetSpecialAbility(SpecialAbility::FearImmunity))
					HasAllAttacks = false;
				break;
			case 'A':
				if (!GetSpecialAbility(SpecialAbility::MeleeImmunity))
					HasAllAttacks = false;
				break;
			case 'B':
				if (!GetSpecialAbility(SpecialAbility::MagicImmunity))
					HasAllAttacks = false;
				break;
			case 'f':
				if (!GetSpecialAbility(SpecialAbility::FleeingImmunity))
					HasAllAttacks = false;
				break;
			case 'O':
				if (!GetSpecialAbility(SpecialAbility::MeleeImmunityExceptBane))
					HasAllAttacks = false;
				break;
			case 'W':
				if (!GetSpecialAbility(SpecialAbility::MeleeImmunityExceptMagical))
					HasAllAttacks = false;
				break;
			case 'H':
				if (!GetSpecialAbility(SpecialAbility::AggroImmunity))
					HasAllAttacks = false;
				break;
			case 'G':
				if (!GetSpecialAbility(SpecialAbility::BeingAggroImmunity))
					HasAllAttacks = false;
				break;
			case 'g':
				if (!GetSpecialAbility(SpecialAbility::CastingFromRangeImmunity))
					HasAllAttacks = false;
				break;
			case 'd':
				if (!GetSpecialAbility(SpecialAbility::FeignDeathImmunity))
					HasAllAttacks = false;
				break;
			case 'Y':
				if (!GetSpecialAbility(SpecialAbility::RangedAttack))
					HasAllAttacks = false;
				break;
			case 'L':
				if (!GetSpecialAbility(SpecialAbility::DualWield))
					HasAllAttacks = false;
				break;
			case 't':
				if (!GetSpecialAbility(SpecialAbility::TunnelVision))
					HasAllAttacks = false;
				break;
			case 'n':
				if (!GetSpecialAbility(SpecialAbility::NoBuffHealFriends))
					HasAllAttacks = false;
				break;
			case 'p':
				if(!GetSpecialAbility(SpecialAbility::PacifyImmunity))
					HasAllAttacks = false;
				break;
			case 'J':
				if(!GetSpecialAbility(SpecialAbility::Leash))
					HasAllAttacks = false;
				break;
			case 'j':
				if(!GetSpecialAbility(SpecialAbility::Tether))
					HasAllAttacks = false;
				break;
			case 'o':
				if(!GetSpecialAbility(SpecialAbility::DestructibleObject))
				{
					HasAllAttacks = false;
					SetDestructibleObject(false);
				}
				break;
			case 'Z':
				if(!GetSpecialAbility(SpecialAbility::HarmFromClientImmunity)){
					HasAllAttacks = false;
				}
				break;
			case 'e':
				if(!GetSpecialAbility(SpecialAbility::AlwaysFlee))
					HasAllAttacks = false;
				break;
			case 'h':
				if(!GetSpecialAbility(SpecialAbility::FleePercent))
					HasAllAttacks = false;
				break;
			default:
				HasAllAttacks = false;
				break;
		}
		parse++;
	}

	return HasAllAttacks;
}

void NPC::FillSpawnStruct(NewSpawn_Struct* ns, Mob* ForWho)
{
	Mob::FillSpawnStruct(ns, ForWho);
	PetOnSpawn(ns);
	// These Fire models register only the neutral variant in RoF2. Change
	// the outgoing appearance after the strict native actors are qualified.
	if (zone && ns->spawn.gender == Gender::Male) {
		const auto type_id = GetNPCTypeID();
		const auto zone_id = zone->GetZoneID();
		const auto instance = zone->GetInstanceID();
		const auto version = zone->GetInstanceVersion();
		const auto race = ns->spawn.race;

		if (m_fire_original_construct && !instance && version == 0 && race == Race::Gigyn) {
			if ((type_id == 490922 && zone_id == 487) ||
			    (type_id == 490923 && zone_id == 481) ||
			    (type_id == 490924 && zone_id == 490)) {
				ns->spawn.gender = Gender::Neuter;
			}
		} else if (zone_id == 490 && instance && version == 1) {
			struct FireStaticAppearance {
				uint32 npc;
				uint16 race;
				uint32 first_spawn;
				uint32 last_spawn;
				uint16 donor_race = 0;
				uint8 donor_body = 0;
				uint8 donor_helm = 0;
			};
			static constexpr FireStaticAppearance actors[] = {
				{490900, Race::Gigyn,   304062000, 304062001},
				{490901, Race::Telmira, 304062002, 304062003},
				{490902, Race::Mephit,  304062004, 304062005},
				{490903, Race::Muddite, 304062006, 304062006},
				{490904, Race::Muddite, 304062007, 304062007},
				{490905, Race::Gigyn,   304062008, 304062008},
				{490906, Race::Gigyn,   304062009, 304062009},
				{490907, Race::Gigyn,   304062010, 304062010},
				{490908, Race::Gigyn,   304062011, 304062011},
				{490909, Race::Gigyn,   304062012, 304062012},
				{490910, Race::Telmira, 304062013, 304062013},
				{490911, Race::Telmira, 304062014, 304062014},
				{490912, Race::Telmira, 304062015, 304062015},
				// Use Temple-loaded donor appearances for these GNL and CWG placements.
				{490917, Race::Gnoll2,    304062020, 304062021, Race::Mephit, 0, 0},
				{490918, Race::Gnomework, 304062022, 304062023, Race::Gigyn, 0, 0},
				{490919, Race::Telmira,   304062024, 304062025},
				{490920, Race::Telmira,   304062026, 304062027},
				{490921, Race::Gnomework, 304062028, 304062029, Race::Gigyn, 1, 1},
			};
			const auto spawn_id = GetSpawnPointID();
			for (const auto &actor : actors) {
				if (type_id == actor.npc && race == actor.race &&
				    spawn_id >= actor.first_spawn && spawn_id <= actor.last_spawn) {
					if (actor.donor_race) {
						ns->spawn.race = actor.donor_race;
						ns->spawn.equip_chest2 = actor.donor_body;
						ns->spawn.helm = actor.donor_helm;
					}
					ns->spawn.gender = Gender::Neuter;
					break;
				}
			}
			if ((type_id == 490913 && race == Race::Gigyn && m_fire_run_helper_attempt) ||
			    (type_id == 490914 && race == Race::Chest && ns->spawn.class_ == Class::LDoNTreasure &&
			     m_fire_run_terminal_attempt)) {
				ns->spawn.gender = Gender::Neuter;
			}
		}
	}
	ns->spawn.is_npc = 1;
	UpdateActiveLight();
	ns->spawn.light       = GetActiveLightType();
	ns->spawn.show_name   = NPCTypedata->show_name;
	ns->spawn.trader      = false;
	ns->spawn.npc_tint_id = GetNpcTintId();
}

void NPC::PetOnSpawn(NewSpawn_Struct* ns)
{
	//Basic settings to make sure swarm pets work properly.
	Mob *swarm_owner = nullptr;
	if (GetSwarmOwner()) {
		swarm_owner = entity_list.GetMobID(GetSwarmOwner());
	}

	if (swarm_owner) {
		if (swarm_owner->IsClient()) {
			SetPetOwnerClient(true); //Simple flag to determine if pet belongs to a client
			SetAllowBeneficial(true);//Allow temp pets to receive buffs and heals if owner is client.
			//This will allow CLIENT swarm pets NOT to be targeted with F8.
			ns->spawn.targetable_with_hotkey = false;
			no_target_hotkey = true;
		} else {
			//NPC cast swarm pets should still be targetable with F8.
			ns->spawn.targetable_with_hotkey = true;
			no_target_hotkey = false;
		}

		SetTempPet(true); //Simple mob flag for checking if temp pet
		swarm_owner->SetTempPetsActive(true); //Necessary fail safe flag set if mob ever had a swarm pet to ensure they are removed.
		swarm_owner->SetTempPetCount(swarm_owner->GetTempPetCount() + 1);

		//Not recommended if using above (However, this will work better on older clients).
		if (RuleB(Pets, UnTargetableSwarmPet)) {
			ns->spawn.bodytype = BodyType::NoTarget;
		}

		if (
			!IsCharmed() &&
			swarm_owner->IsClient() &&
			RuleB(Pets, ClientPetsUseOwnerNameInLastName) &&
			!GetSwarmInfo()->m_familiar
		) {
			const auto& tmp_lastname = fmt::format("{}'s Minion", swarm_owner->GetName());
			if (tmp_lastname.size() < sizeof(ns->spawn.lastName)) {
				strn0cpy(ns->spawn.lastName, tmp_lastname.c_str(), sizeof(ns->spawn.lastName));
			}
		}

		if (
			!IsCharmed() &&
			swarm_owner->IsClient() &&
			RuleB(Pets, ClientPetsUseOwnerNameInLastName) &&
			GetSwarmInfo()->m_familiar
		) {
			const auto& tmp_lastname = fmt::format("{}'s Familiar", swarm_owner->GetName());
			if (tmp_lastname.size() < sizeof(ns->spawn.lastName)) {
				strn0cpy(ns->spawn.lastName, tmp_lastname.c_str(), sizeof(ns->spawn.lastName));
			}
		}

		if (swarm_owner->IsBot()) {
			SetPetOwnerBot(true);
		} else if (swarm_owner->IsNPC()) {
			SetPetOwnerNPC(true);
		}
	} else if (GetOwnerID()) {
		ns->spawn.is_pet = 1;

		if (!IsCharmed()) {
			const auto c = entity_list.GetClientByID(GetOwnerID());
			if (c) {
				SetPetOwnerClient(true);
				if (RuleB(Pets, ClientPetsUseOwnerNameInLastName)) {
					std::string tmp_lastname;

					auto owner = GetOwner();

					switch (GetPetOriginClass()) {
						case Class::Enchanter:
						{
							if (IsCharmSpell(GetPetSpellID())) {
								tmp_lastname = fmt::format("{}'s Thrall", owner->GetCleanName());
							} else {
								tmp_lastname = fmt::format("{}'s Animation", owner->GetCleanName());
							}

							break;
						}
						case Class::Magician:
							tmp_lastname = fmt::format("{}'s Elemental Minion", owner->GetCleanName());
							break;
						case Class::Druid:
							tmp_lastname = fmt::format("{}'s Tiny Bear", owner->GetCleanName());
							break;
						case Class::ShadowKnight:
						case Class::Necromancer:
							tmp_lastname = fmt::format("{}'s Undead Minion", owner->GetCleanName());
							break;
						case Class::Beastlord:
							tmp_lastname = fmt::format("{}'s Warder", owner->GetCleanName());
							break;
						case Class::Shaman:
							tmp_lastname = fmt::format("{}'s Spirit Companion", owner->GetCleanName());
							break;
						case Class::Wizard:
						case Class::Cleric:
							if (GetPetType() == PetType::petFamiliar) {
								tmp_lastname = fmt::format("{}'s Familiar", owner->GetCleanName());
							} else {
								tmp_lastname = fmt::format("{}'s Animated Weapon", owner->GetCleanName());
							}
							break;
						default:
							tmp_lastname = fmt::format("{}'s Minion", owner->GetCleanName());
					}


					if (tmp_lastname.size() < sizeof(ns->spawn.lastName)) {
						strn0cpy(ns->spawn.lastName, tmp_lastname.c_str(), sizeof(ns->spawn.lastName));
					}
				}
			} else {
				Mob* owner = entity_list.GetMob(GetOwnerID());
				if (owner) {
					if (owner->IsBot()) {
						SetPetOwnerBot(true);
					} else if (owner->IsNPC()) {
						SetPetOwnerNPC(true);
					}
				}
			}
		}
	} else {
		ns->spawn.is_pet = 0;
	}
}

void NPC::DoPetCommand(int pet_command_id, Mob* target) {
	switch (pet_command_id) {
		case PET_ATTACK:
			DoPetCommandAttack(target, true);
			break;
		case PET_QATTACK:
			DoPetCommandAttack(target, false);
			break;
		case PET_BACKOFF:
			DoPetCommandBackOff();
			break;
		case PET_HEALTHREPORT:
			DoPetCommandHealthReport();
			break;
		case PET_GETLOST:
			DoPetCommandGetLost();
			break;
		case PET_GUARDHERE:
			DoPetCommandGuardHere();
			break;
		case PET_FOLLOWME:
			DoPetCommandFollowMe();
			break;
		case PET_TAUNT:
			DoPetCommandTaunt(!IsTaunting());
			break;
		case PET_TAUNT_ON:
			DoPetCommandTaunt(true);
			break;
		case PET_TAUNT_OFF:
			DoPetCommandTaunt(false);
			break;
		case PET_GUARDME:
			DoPetCommandGuardMe();
			break;
		case PET_SIT:
			// Toggle: sit unless already sitting. The old `!GetPetOrder() == SPO_Sit`
			// parsed as `(order == SPO_Follow)`, so the toggle on a GUARDING pet ran
			// the stand path and overwrote its order with the stale previous one --
			// the pet silently abandoned its guard post.
			DoPetCommandSit(GetPetOrder() != SPO_Sit);
			break;
		case PET_STANDUP:
			DoPetCommandSit(false);
			break;
		case PET_SITDOWN:
			DoPetCommandSit(true);
			break;
		case PET_HOLD:
			DoPetCommandHold(!IsHeld());
			break;
		case PET_HOLD_ON:
			DoPetCommandHold(true);
			break;
		case PET_HOLD_OFF:
			DoPetCommandHold(false);
			break;
		case PET_GHOLD:
			DoPetCommandGHold(!IsGHeld());
			break;
		case PET_GHOLD_ON:
			DoPetCommandGHold(true);
			break;
		case PET_GHOLD_OFF:
			DoPetCommandGHold(false);
			break;
		case PET_SPELLHOLD:
			DoPetCommandSpellhold(!IsNoCast());
			break;
		case PET_SPELLHOLD_ON:
			DoPetCommandSpellhold(true);
			break;
		case PET_SPELLHOLD_OFF:
			DoPetCommandSpellhold(false);
			break;
		case PET_FOCUS:
			DoPetCommandFocus(!IsFocused());
			break;
		case PET_FOCUS_ON:
			DoPetCommandFocus(true);
			break;
		case PET_FOCUS_OFF:
			DoPetCommandFocus(false);
			break;
		case PET_FEIGN:
			DoPetCommandFeign();
			break;
		case PET_STOP:
			DoPetCommandStop(!IsPetStop());
			break;
		case PET_STOP_ON:
			DoPetCommandStop(true);
			break;
		case PET_STOP_OFF:
			DoPetCommandStop(false);
			break;
		case PET_REGROUP:
			DoPetCommandRegroup(!IsPetRegroup());
			break;
		case PET_REGROUP_ON:
			DoPetCommandRegroup(true);
			break;
		case PET_REGROUP_OFF:
			DoPetCommandRegroup(false);
			break;
		case CUSTOM_PET_ASSIST:
			DoPetCommandAssist(!IsPetAssisting());
			break;
		case CUSTOM_PET_ASSIST_ON:
			DoPetCommandAssist(true);
			break;
		case CUSTOM_PET_ASSIST_OFF:
			DoPetCommandAssist(false);
			break;
	}
	// Charmed chains can leave a pet owned by an NPC -- CastToClient() on that
	// owner is a bad cast, so only a real client gets the stats refresh.
	if (GetOwner() && GetOwner()->IsClient()) {
		GetOwner()->CastToClient()->SendBulkStatsUpdate();
	}
}

Client* NPC::DoPetCommandChecks(int pet_command_id) {
	if (!IsPet() || IsFeared()) {
		return nullptr; // prevent pets from following orders while feared
	}

	if (!GetOwner() || !GetOwner()->IsClient()) {
		return nullptr;
	}

	if (GetPetType() == petFamiliar) {
		return nullptr;
	}

	return GetOwner()->CastToClient();
}

void NPC::ConfigureInitialCommands() {
	Client* owner = DoPetCommandChecks(0);
	int class_id = GetPetOriginClass();

	if (!owner && GetSwarmOwner()) {
		owner = entity_list.GetClientByID(GetSwarmOwner());
		// Swarm pets read the Class::None settings bucket (the one /pet swarm
		// writes). Was a no-op `==` typo; swarm pets have no pet spell id so
		// GetPetOriginClass() already returned None -- this makes it explicit
		// instead of relying on that.
		class_id = Class::None;
	}

	if (!owner) {
		return; // Not a pet
	}

	static const std::pair<uint8, uint8> pet_commands[] = {
		{ CUSTOM_PET_ASSIST,    CUSTOM_PET_ASSIST_ON },
		{ PET_TAUNT,            PET_TAUNT_ON },
		{ PET_HOLD,             PET_HOLD_ON },
		{ PET_GHOLD,            PET_GHOLD_ON },
		{ PET_FOCUS,            PET_FOCUS_ON },
		{ PET_SPELLHOLD,        PET_SPELLHOLD_ON }
	};

	for (const auto& [cmd, cmd_on] : pet_commands) {
		if (owner->GetSavedPetCommand(class_id, cmd)) {
			DoPetCommand(cmd_on);
		}
	}
}

void NPC::DoPetCommandAssist(bool enabled) {
   Client* owner = DoPetCommandChecks(0);

   if (owner) {
   	owner->SetSavedPetCommand(GetPetOriginClass(), CUSTOM_PET_ASSIST, enabled);
   }

   if (!owner && GetSwarmOwner()) {
   	owner = entity_list.GetClientByID(GetSwarmOwner());
   }

   if (!owner) { return; }

   if (enabled) {
   	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'As you command, Master. I will assist you in battle.", GetCleanName()).c_str());
   } else {
   	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'As you command, Master. I will no longer assist you in battle.", GetCleanName()).c_str());
   }

   SetPetAssisting(enabled);
}

void NPC::DoPetCommandAttack(Mob* target, bool force) {
	if (!target) { return; }
	if (target->GetOwnerOrSelf()->IsClient()) { return; }

	Client* owner = DoPetCommandChecks(force ? PET_ATTACK : PET_QATTACK);
	if (!owner && GetSwarmOwner()) {
		owner = entity_list.GetClientByID(GetSwarmOwner());
	}

	if (!owner) { return; }

	if (RuleB(Pets, PetsRequireLoS) && !DoLosChecks(target)) {
		owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'I beg forgiveness, Master. That is not a legal target.", GetCleanName()).c_str());
		return;
	}

	if (!IsAttackAllowed(target)) {
		owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'I beg forgiveness, Master. That is not a legal target.", GetCleanName()).c_str());
		return;
	}

	if (DistanceSquared(GetPosition(), target->GetPosition()) >= RuleR(Aggro, PetAttackRange)) {
		owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'I beg forgiveness, Master. That target is too far away.", GetCleanName()).c_str());
		return;
	}

	if (target->IsMezzed()) {
		owner->MessageString(Chat::PetResponse, CANNOT_WAKE, GetCleanName(), target->GetCleanName());
		return;
	}

	SetFeigned(false);
	SetPetStop(false);
	SetPetRegroup(false);

	if (owner->focused_pet_id == GetID()) {
		owner->SetPetCommandState(PET_BUTTON_SIT, 0);
	}

	if (GetPetOrder() == SPO_Sit || GetPetOrder() == SPO_FeignDeath) {
		SetPetOrder(GetPreviousPetOrder());
		SetAppearance(eaStanding);
	}

	zone->AddAggroMob();
	int hate = 1;

	if (IsEngaged() && force) {
		auto top = GetHateMost();
		if (top && top != target) {
			hate += GetHateAmount(top) - GetHateAmount(target) + 1000;
		}
	}

	AddToHateList(target, hate, hate, true, false, false, SPELL_UNKNOWN, true);
	if (last_attack_target_id != target->GetID()) {
		last_attack_target_id = target->GetID();
		owner->MessageString(Chat::PetResponse, PET_ATTACKING, GetCleanName(), target->GetCleanName());
	}
	SetTarget(target);

	return;
}

void NPC::DoPetCommandAssistOnTarget(Mob* target) {
	if (!target) { return; }
	if (target->GetOwnerOrSelf()->IsClient()) { return; }

	// Assist is an implicit order, so it must lose to every explicit "do not
	// initiate" pet state: /pet ghold, /pet hold, /pet stop and /pet regroup.
	// The AddToHateList calls below pass pet_command = true, which skips the
	// GHold/Hold gate in Mob::AddToHateList (attack.cpp), so without this
	// guard an assisting pet ignores ghold and attacks the owner's target
	// anyway -- which is exactly what makes /pet ghold look broken.
	if (IsGHeld() || IsHeld() || IsPetStop() || IsPetRegroup()) { return; }

	Client* owner = DoPetCommandChecks(PET_ATTACK);
	if (!owner && GetSwarmOwner()) {
		owner = entity_list.GetClientByID(GetSwarmOwner());
	}

	if (!owner) { return; }

	if (GetTarget() && target->GetID() == GetTarget()->GetID()) {
		return;
	}

	if (target->IsMezzed()) {
		owner->MessageString(Chat::PetResponse, CANNOT_WAKE, GetCleanName(), target->GetCleanName());
		return;
	}

	// Check rate limit
	if (!pet_assist_timer.Check()) {
		zone->AddAggroMob();
		int hate = 1;
		AddToHateList(target, hate, hate, true, false, false, SPELL_UNKNOWN, true);
		return;
	}

	SetFeigned(false);
	SetPetStop(false);
	SetPetRegroup(false);

	if (owner->focused_pet_id == GetID()) {
		owner->SetPetCommandState(PET_BUTTON_SIT, 0);
	}

	if (GetPetOrder() == SPO_Sit || GetPetOrder() == SPO_FeignDeath) {
		SetPetOrder(GetPreviousPetOrder());
		SetAppearance(eaStanding);
	}

	zone->AddAggroMob();
	int hate = 1;

	if (IsEngaged()) {
		auto top = GetHateMost();
		if (top && top != target) {
			hate += GetHateAmount(top) - GetHateAmount(target) + 1000;
		}
	}

	AddToHateList(target, hate, hate, true, false, false, SPELL_UNKNOWN, true);
	//owner->MessageString(Chat::PetResponse, PET_ATTACKING, GetCleanName(), target->GetCleanName());
	if (last_assist_target_id != target->GetID()) {
		owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'Assisting you with {}, Master.", GetCleanName(), target->GetCleanName()).c_str());
		last_assist_target_id = target->GetID();
		if (last_attack_target_id != target->GetID()) {
			last_attack_target_id = 0;
		}
	}
	SetTarget(target);

	// Start the rate limit timer
	pet_assist_timer.Start(RuleI(Custom, PetAssistRateLimit));

	return;
}

void NPC::DoPetCommandBackOff() {

	Client* owner = DoPetCommandChecks(PET_BACKOFF);
	if (!owner && GetSwarmOwner()) {
		owner = entity_list.GetClientByID(GetSwarmOwner());
	}

	if (!owner) { return; }

	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'As you command, Master, calming down.", GetCleanName()).c_str());
	last_attack_target_id = 0;
	WipeHateList();
	SetTarget(nullptr);
	SetPetStop(false);
	return;
}

void NPC::DoPetCommandHealthReport() {
    Client* owner = DoPetCommandChecks(PET_HEALTHREPORT);
    if (!owner) { return; }

    owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'I have {} percent of my hit points left, Master. Here is what I have equipped...", GetCleanName(), GetHPRatio()).c_str());

	SendPetStatsWindow(owner);

    for (int i = EQ::invslot::EQUIPMENT_BEGIN; i <= EQ::invslot::EQUIPMENT_END; i++) {
        const EQ::ItemInstance *inst_main = nullptr;
        const EQ::ItemData     *item_data = nullptr;

        EQ::SayLinkEngine linker;
        linker.SetLinkType(EQ::saylink::SayLinkItemInst);

        inst_main = GetInvPublic().GetItem(i);

        if (inst_main) {
            item_data = inst_main->GetItem();
            linker.SetItemInst(inst_main);
        } else {
            item_data = nullptr;
        }

        // Only display slots that have items and aren't special slots
        if (item_data && i != EQ::invslot::slotCharm && i != EQ::invslot::slotPowerSource && i != EQ::invslot::slotAmmo) {
            // Get the slot name
            std::string slot_name = EQ::invslot::GetInvPossessionsSlotName(i);

            // Format as [Item Name] (Slot)
            std::string output = fmt::format("[{}] ({})",
                linker.GenerateLink(),
                slot_name);

            owner->Message(
                Chat::PetResponse, output.c_str()
            );
        }
    }
}

void NPC::SendPetStatsWindow(Client* c)
{
    if (!c || !GetOwner() || !c->IsClient()) {
        return;
    }

    // Check if c is the pet's owner
    if (c->GetID() != GetOwnerID()) {
        return;
    }

    const std::string& color_red    = "red_1";
    const std::string& bright_green = "green";
    const std::string& bright_red   = "red";
    const std::string& yellow       = "green_yellow";
    const std::string& header_color = "royal_blue";
    const std::string& standard_text = "white";  // Add standard white color for non-highlighted text

    std::string final_string;

    // Basic Info Table
    std::string basic_info_rows = DialogueWindow::TableRow(
        DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text,
            fmt::format("Level: {} (Pet Power: {})", std::to_string(GetLevel()), m_pet_power)))
    );
    final_string += DialogueWindow::Table(basic_info_rows);

    // Health Table
    int current_hp = GetHP();
    int max_hp = GetMaxHP();
    std::string cur_field = Strings::Commify(current_hp);
    std::string total_field = Strings::Commify(max_hp);

    // Calculate health percentage and determine appropriate color
    float hp_percent = (max_hp > 0) ? (static_cast<float>(current_hp) / static_cast<float>(max_hp) * 100.0f) : 0.0f;
    std::string hp_color;

    if (hp_percent >= 75.0f) {
        hp_color = bright_green;  // 75%+ = green
    } else if (hp_percent >= 25.0f) {
        hp_color = yellow;        // 25-75% = yellow
    } else {
        hp_color = bright_red;    // <25% = red
    }

    std::string health_row = DialogueWindow::TableRow(
        fmt::format(
            "{}{}",
            DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, "Health ")),
            DialogueWindow::TableCell(
                fmt::format(
                    "{} / {}",
                    DialogueWindow::ColorMessage(hp_color, cur_field),
                    DialogueWindow::ColorMessage(standard_text, total_field)
                )
            )
        )
    );

    final_string += DialogueWindow::Table(health_row);

    // Combat Stats Table
	std::string combat_stats_rows;

	// Calculate base damage
	int min_damage_base = GetMinDamage();
	int max_damage_base = GetBaseDamage();

	// Track weapon modifiers
	int primary_weapon_mod = 0;
	int secondary_weapon_mod = 0;

	// Get haste modifiers for delay calculation
	int current_haste = GetHaste();
	float haste_factor = static_cast<float>(current_haste) / 100.0f;
	int hhe = itembonuses.HundredHands + spellbonuses.HundredHands;

	// Default delay for weapons
	int default_delay = 3500;
	bool has_two_hander = false;

	// Process primary weapon
	const EQ::ItemInstance *weapon_instance_main = GetInv().GetItem(EQ::invslot::slotPrimary);
	if (weapon_instance_main && weapon_instance_main->GetItem()) {
		primary_weapon_mod = weapon_instance_main->GetItemWeaponDamage(true);

		// Check if two-handed
		int item_type = weapon_instance_main->GetItem()->ItemType;
		has_two_hander = (item_type == EQ::item::ItemType2HSlash ||
						item_type == EQ::item::ItemType2HBlunt ||
						item_type == EQ::item::ItemType2HPiercing);

		// Normalization for damage calculations
		float attack_delay = static_cast<float>(GetAttackDelay());
		if (weapon_instance_main->GetItem()->Delay > 0) {
			float normalization_factor = (static_cast<float>(weapon_instance_main->GetItem()->Delay) / (attack_delay/100.0f));
			primary_weapon_mod = static_cast<int>(primary_weapon_mod * normalization_factor);
		}
	}

	// Process offhand weapon
	const EQ::ItemInstance *weapon_instance_off = GetInv().GetItem(EQ::invslot::slotSecondary);
	if (weapon_instance_off && weapon_instance_off->GetItem() && !has_two_hander) {
		// Only process if pet can dual wield
		bool can_dual_wield = true;  // Simplified check for this example

		if (can_dual_wield) {
			secondary_weapon_mod = weapon_instance_off->GetItemWeaponDamage(true);

			// Normalization for damage calculations
			float attack_delay = static_cast<float>(GetAttackDelay());
			if (weapon_instance_off->GetItem()->Delay > 0) {
				float normalization_factor = (static_cast<float>(weapon_instance_off->GetItem()->Delay) / (attack_delay/100.0f));
				secondary_weapon_mod = static_cast<int>(secondary_weapon_mod * normalization_factor);
			}
		}
	}

	// Primary weapon details
	int pri_delay = default_delay;
	int total_pri_damage = min_damage_base + max_damage_base + primary_weapon_mod;

	if (weapon_instance_main && weapon_instance_main->GetItem()) {
		pri_delay = weapon_instance_main->GetItem()->Delay * 100;
	}

	// Calculate primary delay with haste
	int modified_pri_delay = 0;
	if (current_haste <= 0) {
		modified_pri_delay = pri_delay * (1.0f - haste_factor);
	} else if (current_haste < 100) {
		modified_pri_delay = pri_delay * (2.0f - haste_factor);
	} else {
		modified_pri_delay = pri_delay * (1.0f / (haste_factor));
	}

	// Format main hand damage range
	std::string main_damage_text = fmt::format("{}-{}",
		Strings::Commify(min_damage_base),
		Strings::Commify(total_pri_damage));

	// Add primary weapon row
	combat_stats_rows += DialogueWindow::TableRow(
		DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, "Main Hand:")) +
		DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, fmt::format("DMG {}, Delay {}",
			main_damage_text,
			Strings::Commify(modified_pri_delay / 100)))) // Convert to two-digit representation
	);

	// Secondary weapon details (only show if not using two-hander)
	if (!has_two_hander && weapon_instance_off && weapon_instance_off->GetItem()) {
		int sec_delay = weapon_instance_off->GetItem()->Delay * 100;
		int total_sec_damage = min_damage_base + secondary_weapon_mod;

		// Calculate secondary delay with haste
		int modified_sec_delay = 0;
		if (current_haste <= 0) {
			modified_sec_delay = sec_delay * (1.0f - haste_factor);
		} else if (current_haste < 100) {
			modified_sec_delay = sec_delay * (2.0f - haste_factor);
		} else {
			modified_sec_delay = sec_delay * (1.0f / (haste_factor));
		}

		// Format offhand damage range
		std::string off_damage_text = fmt::format("{}-{}",
			Strings::Commify(static_cast<int>(min_damage_base * 0.62)), // Apply offhand penalty
			Strings::Commify(static_cast<int>((min_damage_base + secondary_weapon_mod) * 0.62))); // Apply offhand penalty

		// Add secondary weapon row
		combat_stats_rows += DialogueWindow::TableRow(
			DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, "Off Hand:")) +
			DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, fmt::format("DMG {}, Delay {}",
				off_damage_text,
				Strings::Commify(modified_sec_delay / 100)))) // Convert to two-digit representation
		);
	}

	// Other combat stats (remove the separate base damage row)
	combat_stats_rows += DialogueWindow::TableRow(
		DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, "ATK")) +
		DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, Strings::Commify(GetATK())))
	);

    combat_stats_rows += DialogueWindow::TableRow(
        DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, "MIT")) +
        DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, Strings::Commify(GetMitigationAC())))
    );

    combat_stats_rows += DialogueWindow::TableRow(
        DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, "EVA")) +
        DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, Strings::Commify(GetTotalDefense())))
    );

    final_string += DialogueWindow::Table(combat_stats_rows);

    // Get owner pointer for use in later sections
    auto owner = GetOwner();

    // NEW SECTION: Owner Abilities (Inherited)
    // Only create this section if we have an owner
    if (owner) {
        final_string += DialogueWindow::ColorMessage(header_color, "Owner Abilities");

        std::string owner_abilities_table;

        // Define pairs for owner-granted abilities
        struct OwnerAbilityPair {
            std::string left_name;
            std::string left_value;
            std::string right_name;
            std::string right_value;
        };

        std::vector<OwnerAbilityPair> owner_pairs;

        // Flurry and Critical Hit (logical pairing - both melee-related offensive abilities)
        int flurry_chance = owner->GetSpellBonuses().PetFlurry + owner->GetAABonuses().PetFlurry + spellbonuses.FlurryChance;
        int critical_chance = owner->GetSpellBonuses().PetCriticalHit + owner->GetAABonuses().PetCriticalHit;

        owner_pairs.push_back({
            "Flurry Rate", flurry_chance > 0 ? fmt::format("{}/{}%", Strings::Commify(flurry_chance), RuleI(Custom, PetFlurryAACap)) : "0/0%",
            "Crit Rate", critical_chance > 0 ? fmt::format("{}/{}%", Strings::Commify(critical_chance), RuleI(Custom, PetCriticalAACap)) : "0/0%"
        });

        // Extra Mitigation and Extra Avoidance (logical pairing - both defensive abilities)
        int mitigation_chance = owner->GetSpellBonuses().PetMeleeMitigation + owner->GetAABonuses().PetMeleeMitigation;
        int avoidance_chance = owner->GetSpellBonuses().PetAvoidance + owner->GetAABonuses().PetAvoidance;

        owner_pairs.push_back({
            "Extra Mitigation", mitigation_chance > 0 ? fmt::format("{}%", Strings::Commify(mitigation_chance)) : "0%",
            "Extra Avoidance", avoidance_chance > 0 ? fmt::format("{}%", Strings::Commify(avoidance_chance)) : "0%"
        });

        // Generate the table rows from pairs
        for (const auto& pair : owner_pairs) {
            owner_abilities_table += DialogueWindow::TableRow(
                DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, pair.left_name)) +
                DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, pair.left_value)) +
                DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, pair.right_name)) +
                DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, pair.right_value))
            );
        }

        final_string += DialogueWindow::Table(owner_abilities_table);
    }

    // Special Abilities Section (Revised with better pairing)
    final_string += DialogueWindow::ColorMessage(header_color, "Special Abilities");

    // Create paired display for special abilities
    std::string special_abilities_table;

    // Define pairs of abilities to display side by side
    struct SpecialAbilityPair {
        std::string left_name;
        std::string left_value;
        std::string right_name;
        std::string right_value;
    };

    std::vector<SpecialAbilityPair> ability_pairs;

    // Haste and Combat Effects (both affect combat speed/frequency)
	int hp_regen = GetHPRegen();
    ability_pairs.push_back({
        "Haste", fmt::format("{}%", Strings::Commify(GetHaste() - 100)),
        "HP Regen", hp_regen > 0 ? fmt::format("{}/tick", Strings::Commify(hp_regen)) : "0/tick"
    });

    // Spell Damage and Heal Amount (both spell output related)
    int spell_damage = GetSharedSpellDamage();
    int heal_amount = GetSharedHealAmount();
    ability_pairs.push_back({
        "Spell Damage", spell_damage > 0 ? Strings::Commify(spell_damage) : "0",
        "Heal Amount", heal_amount > 0 ? Strings::Commify(heal_amount) : "0"
    });

    // Spell Shield and DoT Shield (both magical defense)
    int spell_shield = spellbonuses.SpellShield + itembonuses.SpellShield;
    int dot_shield = spellbonuses.DoTShielding + itembonuses.DoTShielding;
    ability_pairs.push_back({
        "Spell Shield", spell_shield > 0 ? fmt::format("{}%", Strings::Commify(spell_shield)) : "0%",
        "DoT Shield", dot_shield > 0 ? fmt::format("{}%", Strings::Commify(dot_shield)) : "0%"
    });

    // Shielding and DS Mitigation (both physical defense)
    int shielding = spellbonuses.MeleeMitigation + itembonuses.MeleeMitigation;
    int ds_mitigation = spellbonuses.DSMitigation + itembonuses.DSMitigation;
    ability_pairs.push_back({
        "Shielding", shielding > 0 ? fmt::format("{}/{}%", Strings::Commify(shielding), RuleI(Character, ItemShieldingCap)) : "0/0%",
        "DS Mitigation", ds_mitigation > 0 ? fmt::format("{}%", Strings::Commify(ds_mitigation)) : "0%"
    });

    // Critical Spell Chance and Critical Spell Damage (related spell crit stats)
    int crit_spell_chance = GetSharedCriticalSpellChance();
    int crit_spell_dmg = GetSharedSpellCritDmgIncrease() + GetSharedSpellCritDmgIncNoStack();
    ability_pairs.push_back({
        "Critical Spell Chance", crit_spell_chance > 0 ? fmt::format("{}%", Strings::Commify(crit_spell_chance)) : "0%",
        "Critical Spell Damage", crit_spell_dmg > 0 ? fmt::format("{}%", Strings::Commify(crit_spell_dmg)) : "0%"
    });

    // Critical DoT Chance and Critical DoT Damage (related DoT crit stats)
    int crit_dot_chance = GetSharedCriticalDoTChance();
    int crit_dot_dmg = GetSharedDotCritDmgIncrease();
    ability_pairs.push_back({
        "Critical DoT Chance", crit_dot_chance > 0 ? fmt::format("{}%", Strings::Commify(crit_dot_chance)) : "0%",
        "Critical DoT Damage", crit_dot_dmg > 0 ? fmt::format("{}%", Strings::Commify(crit_dot_dmg)) : "0%"
    });

    // Critical Heal Chance and Critical HoT (related healing crit stats)
    int crit_heal_chance = GetSharedCriticalHealChance();
    int crit_hot = GetSharedCriticalHealOverTime();
    ability_pairs.push_back({
        "Critical Heal Chance", crit_heal_chance > 0 ? fmt::format("{}%", Strings::Commify(crit_heal_chance)) : "0%",
        "Critical HoT Chance", crit_hot > 0 ? fmt::format("{}%", Strings::Commify(crit_hot)) : "0%"
    });

    // Generate the table rows from pairs
    for (const auto& pair : ability_pairs) {
        special_abilities_table += DialogueWindow::TableRow(
            DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, pair.left_name)) +
            DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, pair.left_value)) +
            DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, pair.right_name)) +
            DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, pair.right_value))
        );
    }

    final_string += DialogueWindow::Table(special_abilities_table);

    // Stats and Resists Section
    final_string += DialogueWindow::ColorMessage(header_color, "Statistics and Resistances");

    std::string stats_table;

    // Stat-resist pairs
    struct StatResistPair {
        std::string stat_name;
        std::string resist_name;
        std::string stat_value;
        std::string resist_value;
    };

    std::vector<StatResistPair> pairs = {
        {"Agility", "Cold", Strings::Commify(GetAGI()), Strings::Commify(GetCR())},
        {"Dexterity", "Disease", Strings::Commify(GetDEX()), Strings::Commify(GetDR())},
        {"Intelligence", "Fire", Strings::Commify(GetINT()), Strings::Commify(GetFR())},
        {"Stamina", "Magic", Strings::Commify(GetSTA()), Strings::Commify(GetMR())},
        {"Strength", "Poison", Strings::Commify(GetSTR()), Strings::Commify(GetPR())},
        {"Wisdom", "", Strings::Commify(GetWIS()), ""},
        {"Charisma", "", Strings::Commify(GetCHA()), ""}
    };

    for (const auto& pair : pairs) {
        stats_table += DialogueWindow::TableRow(
            DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, pair.stat_name)) +
            DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, pair.stat_value)) +
            DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, pair.resist_name)) +
            DialogueWindow::TableCell(DialogueWindow::ColorMessage(standard_text, pair.resist_value))
        );
    }

    final_string += DialogueWindow::Table(stats_table);

    // Send window to client with no buttons
    c->SendWindow(
        0,
        POPUPID_PET_STATS_WINDOW,
        0,          // No buttons
        "",         // Empty for no button text
        "",         // Empty for no button text
        0,
        1,
        this,
        fmt::format("Pet Stats: {}", GetCleanName()).c_str(),
        final_string.c_str()
    );
}

void NPC::DoPetCommandGetLost() {
	Client* owner = DoPetCommandChecks(PET_GETLOST);
	if (!owner) { return; }

	if (Charmed() || GetPetType() == petCharmed) { return; }

	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'As you wish, oh great one.", GetCleanName()).c_str());
	owner->RemovePet(this);

	Depop();
}

void NPC::DoPetCommandGuardHere() {
	Client* owner = DoPetCommandChecks(PET_GETLOST);
	if (!owner) { return; }

	SetFeigned(false);
	SetAppearance(eaStanding);
	SetPetOrder(SPO_Guard);
	SetPetStop(false);
	SaveGuardSpot(GetPosition());

	if (!GetTarget()) {
		StopNavigation();
	}

	if (owner->focused_pet_id == GetID()) {
		owner->SetPetCommandState(PET_BUTTON_SIT, 0);
	}

	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'Guarding this spot with my life, splendid one.", GetCleanName()).c_str());
}

void NPC::DoPetCommandFollowMe() {
	Client* owner = DoPetCommandChecks(PET_GETLOST);
	if (!owner) { return; }

	SetFeigned(false);
	SetPetOrder(SPO_Follow);
	SetAppearance(eaStanding);
	SetPetStop(false);

	if (owner->focused_pet_id == GetID()) {
		owner->SetPetCommandState(PET_BUTTON_SIT, 0);
	}

	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'Following you, Master.", GetCleanName()).c_str());
}

void NPC::DoPetCommandTaunt(bool enabled) {
   Client* owner = DoPetCommandChecks(PET_GETLOST);
   if (!owner) { return; }

   if (owner) {
   	owner->SetSavedPetCommand(GetPetOriginClass(), PET_TAUNT, enabled);
   }

   SetTaunting(enabled);

   if (owner->focused_pet_id == GetID()) {
   	LogDebug("Attempting to set button state");
   	owner->SetPetCommandState(PET_BUTTON_TAUNT, enabled);
   } else {
   	LogDebug("Not eligible for button state update");
   }

   if (IsTaunting()) {
   	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'Taunting attackers as ordered, Master.", GetCleanName()).c_str());
   } else {
   	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'No longer taunting attackers, Master.", GetCleanName()).c_str());
   }
}

void NPC::DoPetCommandGuardMe() {
	Client* owner = DoPetCommandChecks(PET_GETLOST);
	if (!owner) { return; }

	SetFeigned(false);
	SetPetStop(false);
	SetAppearance(eaStanding);
	SetPetOrder(SPO_Follow);

	DoPetCommandHold(false);
	DoPetCommandGHold(false);
	DoPetCommandTaunt(true);

	if (owner->focused_pet_id == GetID()) {
		owner->SetPetCommandState(PET_BUTTON_SIT, 0);
	}

	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'Guarding you, Master.", GetCleanName()).c_str());
}

void NPC::DoPetCommandSit(bool enabled) {
	Client* owner = DoPetCommandChecks(PET_GETLOST);
	if (!owner) { return; }

	SetFeigned(false);

	owner->SetPetCommandState(PET_BUTTON_SIT, enabled);
	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'Changing position, Master.", GetCleanName()).c_str());

	if (enabled) {
		last_attack_target_id = 0; // Reset attack target when sitting
		SetPetOrder(SPO_Sit);
		SetRunAnimSpeed(0);
		InterruptSpell();
		SetAppearance(eaSitting);
	} else {
		SetPetOrder(GetPreviousPetOrder());
		SetAppearance(eaStanding);
	}
}

void NPC::DoPetCommandHold(bool enabled) {
   Client* owner = DoPetCommandChecks(PET_GETLOST);

   if (owner) {
   	owner->SetSavedPetCommand(GetPetOriginClass(), PET_HOLD, enabled);
   }

   if (!owner && GetSwarmOwner()) {
   	owner = entity_list.GetClientByID(GetSwarmOwner());
   }

   if (!owner) { return; }

   SetHeld(enabled);

   if (enabled) {
	last_attack_target_id = 0; // Reset attack target when held
   	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'Waiting for your order to attack, Master.", GetCleanName()).c_str());
   } else {
   	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'Attacking at will, Master.", GetCleanName()).c_str());
   }
}

void NPC::DoPetCommandGHold(bool enabled) {
   Client* owner = DoPetCommandChecks(PET_GETLOST);

   if (owner) {
   	owner->SetSavedPetCommand(GetPetOriginClass(), PET_GHOLD, enabled);
   }

   if (!owner && GetSwarmOwner()) {
   	owner = entity_list.GetClientByID(GetSwarmOwner());
   }

   if (!owner) { return; }

   SetGHeld(enabled);

   if (enabled) {
	last_attack_target_id = 0; // Reset attack target when held
   	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'Waiting for your order to attack any new targets, Master.", GetCleanName()).c_str());
   } else {
   	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'Attacking at will, Master.", GetCleanName()).c_str());
   }
}

void NPC::DoPetCommandSpellhold(bool enabled) {
   Client* owner = DoPetCommandChecks(PET_GETLOST);

   if (owner) {
   	owner->SetSavedPetCommand(GetPetOriginClass(), PET_SPELLHOLD, enabled);
   }

   if (!owner && GetSwarmOwner()) {
   	owner = entity_list.GetClientByID(GetSwarmOwner());
   }

   if (!owner) { return; }

   SetNoCast(enabled);

   if (enabled) {
   	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'No longer casting spells, Master.", GetCleanName()).c_str());
   } else {
   	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'Casting spells at will, Master.", GetCleanName()).c_str());
   }
}

void NPC::DoPetCommandFocus(bool enabled) {
   Client* owner = DoPetCommandChecks(PET_GETLOST);

   if (owner) {
   	owner->SetSavedPetCommand(GetPetOriginClass(), PET_FOCUS, enabled);
   }

   if (!owner && GetSwarmOwner()) {
   	owner = entity_list.GetClientByID(GetSwarmOwner());
   }

   if (!owner) { return; }

   SetFocused(enabled);

   if (enabled) {
   	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'Focusing on a single target, Master.", GetCleanName()).c_str());
   } else {
   	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'No longer focusing on a single target, Master.", GetCleanName()).c_str());
   }
}

void NPC::DoPetCommandFeign() {
	Client* owner = DoPetCommandChecks(PET_GETLOST);
	if (!owner) { return; }

	owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'Playing dead, Master.", GetCleanName()).c_str());

	int pet_fd_chance = aabonuses.FeignedMinionChance + 25;
	LogDebug("FeignedMinionChance: [{}]", pet_fd_chance);
	if (!GetFeigned() && zone->random.Int(0, 99) > pet_fd_chance) {
		SetFeigned(false);
		entity_list.MessageCloseString(this, false, 200, 10, STRING_FEIGNFAILED, GetCleanName());
	} else {
		last_attack_target_id = 0;  // Reset attack target when feigning
		bool has_aggro_immunity = GetSpecialAbility(SpecialAbility::AggroImmunity);
		SetSpecialAbility(SpecialAbility::AggroImmunity, 1);
		WipeHateList();
		SetPetOrder(SPO_FeignDeath);
		SetRunAnimSpeed(0);
		StopNavigation();
		SetAppearance(eaDead);
		SetFeigned(true);
		SetTarget(nullptr);
		InterruptSpell();

		if (!has_aggro_immunity) {
			SetSpecialAbility(SpecialAbility::AggroImmunity, 0);
		}
	}
}

void NPC::DoPetCommandStop(bool enabled) {
	Client* owner = DoPetCommandChecks(PET_GETLOST);
	if (!owner && GetSwarmOwner()) {
		owner = entity_list.GetClientByID(GetSwarmOwner());
	}

	if (!owner) { return; }

	SetPetStop(enabled);

	if (enabled) {
		last_attack_target_id = 0; // Reset attack target when stopping
		owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'As you wish, oh great one.", GetCleanName()).c_str());
	}
}

void NPC::DoPetCommandRegroup(bool enabled) {
	Client* owner = DoPetCommandChecks(PET_GETLOST);
	if (!owner && GetSwarmOwner()) {
		owner = entity_list.GetClientByID(GetSwarmOwner());
	}

	if (!owner) { return; }

	SetPetRegroup(enabled);

	if (enabled) {
		owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'Regrouping with you, oh great one.", GetCleanName()).c_str());
	} else {
		owner->Message(Chat::PetResponse, fmt::format("{} tells you, 'No longer regrouping with you, oh great one.", GetCleanName()).c_str());
	}
}

void NPC::SetLevel(uint8 in_level, bool command)
{
	if(in_level > level)
		SendLevelAppearance();
	level = in_level;
	SendAppearancePacket(AppearanceType::WhoLevel, in_level);
}

uint8_t NPC::GetFabledLootTier() const
{
	const uint8_t tier = zone ? zone->fabled.Season().loot_tier : 0;
	return tier ? tier : 2;
}

// NMS Fabled season — promote this NPC using its roster row (FABLED-ENCOUNTERS.md §6.5).
// Runs once per Fabled: from Spawn2::Process after loot and before entity_list.AddNPC
// (already_spawned=false), or from #fabled force on a live NPC (already_spawned=true).
void NPC::ApplyFabled(bool already_spawned)
{
	const FabledNpcRow *row = m_fabled_row;
	if (!row) {
		return;
	}

	// A live NPC that already carries the marker was promoted once; applying the multipliers again
	// would compound them. (On the spawn path the marker is present only on a zone-state resume,
	// where the NPC was rebuilt from npc_types and needs the promotion re-applied.)
	if (already_spawned && EntityVariableExists("fabled")) {
		return;
	}

	// Name. orig_name is left alone so name-keyed kill logic can use GetOrigName() (§6.6).
	// The NPC constructor already runs RemoveNumbers + MakeNameUnique on an unregistered NPC, so
	// doing the same here before AddNPC is safe; TempName is only used on a live NPC because it
	// also broadcasts OP_MobRename, which a spawn packet that has not been sent yet does not need.
	char fabled_name[64];
	strn0cpy(fabled_name, fmt::format("{}{}", FabledDefaults::NamePrefix, GetOrigName()).c_str(), sizeof(fabled_name));
	if (already_spawned) {
		TempName(fabled_name);
	}
	else {
		EntityList::RemoveNumbers(fabled_name);
		entity_list.MakeNameUnique(fabled_name);
		SetName(fabled_name);
		clean_name[0] = 0;
	}

	// Level. row->level is already clamped to Character:MaxLevel by ZoneFabled::LoadRoster.
	const uint8 base_level = GetLevel();
	const uint8 target     = row->level ? row->level : base_level;
	const int   delta      = std::max(0, static_cast<int>(target) - static_cast<int>(base_level));

	if (target != base_level) {
		if (already_spawned) {
			SetLevel(target); // sends the level-appearance packets to nearby clients
		}
		else {
			level = target;   // not registered yet: no entity id, so no packets; the spawn packet carries it
		}
		RecalculateSkills();
		ReloadSpells();
	}

	// Stats. Row overrides win; a multiplier < 0 derives from the level delta (FabledDefaults).
	const float hp_mult      = row->hp_mult      >= 0.0f ? row->hp_mult      : 1.0f + FabledDefaults::HpPerLevel  * delta;
	const float min_hit_mult = row->min_hit_mult >= 0.0f ? row->min_hit_mult : 1.0f + FabledDefaults::HitPerLevel * delta;
	const float max_hit_mult = row->max_hit_mult >= 0.0f ? row->max_hit_mult : 1.0f + FabledDefaults::HitPerLevel * delta;

	const int64 new_max_hp  = std::max<int64>(1, static_cast<int64>(std::llround(static_cast<double>(base_hp) * hp_mult)));
	const int   new_min_hit = std::max(1, static_cast<int>(std::lround(min_dmg * min_hit_mult)));
	const int   new_max_hit = std::max(new_min_hit, static_cast<int>(std::lround(max_dmg * max_hit_mult)));

	// ModifyNPCStat keeps #showstats / mob_info honest and records modify_stat_* entity variables.
	// max_hit is applied first so min_hit is not clamped down by the old max.
	ModifyNPCStat("max_hp", std::to_string(new_max_hp));
	ModifyNPCStat("max_hit", std::to_string(new_max_hit));
	ModifyNPCStat("min_hit", std::to_string(new_min_hit));

	// Charm removal restores these; keep the Fabled values so a charmed Fabled does not revert.
	default_min_dmg = min_dmg;
	default_max_dmg = max_dmg;

	if (row->npc_spells_id) {
		ModifyNPCStat("npc_spells_id", std::to_string(row->npc_spells_id));
	}

	if (!row->special_abilities_append.empty()) {
		// ProcessSpecialAbilities clears before it parses, so the DB string is re-supplied.
		std::string abilities = default_special_abilities;
		if (!abilities.empty()) {
			abilities += "^";
		}
		abilities += row->special_abilities_append;

		ModifyNPCStat("special_abilities", abilities);
		strn0cpy(default_special_abilities, abilities.c_str(), sizeof(default_special_abilities));
	}

	SetHP(GetMaxHP());

	// Persisted with zone state; Spawn2::Process re-attaches the row on resume when it is present.
	SetEntityVariable("fabled", "1");

	// Loot already rolled at the base tier (#fabled force): force the season tier in place.
	// The spawn path never gets here — DoUpgradeLoot saw IsFabled() while the table was rolled.
	if (already_spawned) {
		const uint32 tier = GetFabledLootTier();

		std::vector<std::pair<uint32, uint16>> retier;
		for (const auto *l: m_loot_items) {
			if (l->item_id / 1000000 < tier) {
				retier.emplace_back(l->item_id, l->charges);
			}
		}

		// AddLootDropFixed refuses while the resume flag is set; a live NPC is not resuming now.
		const bool was_resuming = m_resumed_from_zone_suspend;
		m_resumed_from_zone_suspend = false;

		for (const auto &[item_id, charges]: retier) {
			const uint32 new_id = (item_id % 1000000) + tier * 1000000;
			if (new_id == item_id || !database.GetItem(new_id)) {
				continue;
			}
			RemoveItem(item_id);
			AddItem(new_id, charges);
		}

		m_resumed_from_zone_suspend = was_resuming;
	}

	LogSpawns(
		"Fabled promote: [{}] npc_id [{}] level [{}] -> [{}] hp [{}] hits [{}]-[{}] spells [{}] already_spawned [{}]",
		GetName(),
		GetNPCTypeID(),
		base_level,
		GetLevel(),
		GetMaxHP(),
		min_dmg,
		max_dmg,
		GetNPCSpellsID(),
		already_spawned
	);
}

void NPC::ModifyNPCStat(const std::string& stat, const std::string& value)
{
	auto stat_lower = Strings::ToLower(stat);

	auto variable_key = fmt::format(
		"modify_stat_{}",
		stat_lower
	);

	SetEntityVariable(variable_key, value);

	LogNPCScaling("NPC::ModifyNPCStat: Key [{}] Value [{}] ", variable_key, value);

	if(RuleB(SodProgression,EnableOceangreenSlice)&&zone&&zone->GetZoneID()==467&&zone->GetInstanceID()&&
	 (zone->GetInstanceVersion()==1||zone->GetInstanceVersion()==2)) {
		if(stat_lower=="sod_resident_owned") {
			switch(GetNPCTypeID()) {
			case 467059:case 467060:case 467061:case 467062:case 467064:case 467065:case 467067:case 467068:
			case 467070:case 467072:case 467075:case 467078:case 467079:case 467080:case 467081:case 467085:
				if(!NPCTypedata_ours)NPCTypedata_ours=new NPCType(*NPCTypedata);return;
			default:return;
			}
		}
		if(stat_lower=="sod_diversion_exp"&&zone->GetInstanceVersion()==2&&GetNPCTypeID()==467924) {
			switch(GetSpawnPointID()) {
			case 304064037:case 304064038:case 304064039:case 304064040:case 304064041:
			case 304064042:case 304064043:case 304064044:case 304064045:
				if(!NPCTypedata_ours)NPCTypedata_ours=new NPCType(*NPCTypedata);
				NPCTypedata_ours->exp_mod=100;return; // Ordinary combat profile only; post-event instances stay0.
			default:return;
			}
		}
	}
	if(stat_lower=="sod_walkspeed" && GetNPCTypeID()==467912 &&
	 RuleB(SodProgression,EnableOceangreenSlice)&&zone&&zone->GetZoneID()==468&&zone->GetInstanceVersion()==1) {
		walkspeed=0.7f;base_walkspeed=28;return;
	}
	if (stat_lower == "ac") {
		AC = Strings::ToInt(value);
		CalcAC();
		return;
	}
	else if (stat_lower == "str") {
		STR = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "sta") {
		STA = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "agi") {
		AGI = Strings::ToInt(value);
		CalcAC();
		return;
	}
	else if (stat_lower == "dex") {
		DEX = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "wis") {
		WIS = Strings::ToInt(value);
		CalcMaxMana();
		return;
	}
	else if (stat_lower == "int" || stat_lower == "_int") {
		INT = Strings::ToInt(value);
		CalcMaxMana();
		return;
	}
	else if (stat_lower == "cha") {
		CHA = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "max_hp") {
		base_hp = Strings::ToBigInt(value);

		CalcMaxHP();
		if (current_hp > max_hp) {
			current_hp = max_hp;
		}

		return;
	}
	else if (stat_lower == "max_mana") {
		npc_mana = Strings::ToUnsignedBigInt(value);
		CalcMaxMana();
		if (current_mana > max_mana) {
			current_mana = max_mana;
		}
		return;
	}
	else if (stat_lower == "mr") {
		MR = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "fr") {
		FR = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "cr") {
		CR = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "cor") {
		Corrup = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "pr") {
		PR = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "dr") {
		DR = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "phr") {
		PhR = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "runspeed") {
		runspeed       = Strings::ToFloat(value);
		base_runspeed  = (int) (runspeed * 40.0f);
		base_walkspeed = base_runspeed * 100 / 265;
		walkspeed      = ((float) base_walkspeed) * 0.025f;
		base_fearspeed = base_runspeed * 100 / 127;
		fearspeed      = ((float) base_fearspeed) * 0.025f;
		CalcBonuses();
		return;
	}
	else if (stat_lower == "special_attacks") {
		NPCSpecialAttacks(value.c_str(), 0, true);
		return;
	}
	else if (stat_lower == "special_abilities") {
		ProcessSpecialAbilities(value);
		return;
	}
	else if (stat_lower == "attack_speed") {
		attack_speed = Strings::ToFloat(value);
		CalcBonuses();
		return;
	}
	else if (stat_lower == "attack_delay") {
		/* TODO: fix DB */
		attack_delay = Strings::ToInt(value) * 100;
		CalcBonuses();
		return;
	}
	else if (stat_lower == "atk") {
		ATK = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "accuracy") {
		accuracy_rating = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "avoidance") {
		avoidance_rating = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "trackable") {
		trackable = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "min_hit") {
		min_dmg = Strings::ToInt(value);
		// Clamp max_dmg to be >= min_dmg
		max_dmg = std::max(min_dmg, max_dmg);
		base_damage = round((max_dmg - min_dmg) / 1.9);
		min_damage  = min_dmg - round(base_damage / 10.0);
		return;
	}
	else if (stat_lower == "max_hit") {
		max_dmg = Strings::ToInt(value);
		// Clamp min_dmg to be <= max_dmg
		min_dmg = std::min(min_dmg, max_dmg);
		base_damage = round((max_dmg - min_dmg) / 1.9);
		min_damage  = min_dmg - round(base_damage / 10.0);
		return;
	}
	else if (stat_lower == "attack_count") {
		attack_count = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "see_invis") {
		see_invis = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "see_invis_undead") {
		see_invis_undead = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "see_hide") {
		see_hide = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "see_improved_hide") {
		see_improved_hide = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "hp_regen") {
		hp_regen = Strings::ToBigInt(value);
		return;
	}
	else if (stat_lower == "hp_regen_per_second") {
		hp_regen_per_second = Strings::ToBigInt(value);
		return;
	}
	else if (stat_lower == "mana_regen") {
		mana_regen = Strings::ToBigInt(value);
		return;
	}
	else if (stat_lower == "level") {
		SetLevel(Strings::ToInt(value));
		return;
	}
	else if (stat_lower == "aggro") {
		pAggroRange = Strings::ToFloat(value);
		return;
	}
	else if (stat_lower == "assist") {
		pAssistRange = Strings::ToFloat(value);
		return;
	}
	else if (stat_lower == "slow_mitigation") {
		slow_mitigation = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "loottable_id") {
		m_loottable_id = Strings::ToFloat(value);
		return;
	}
	else if (stat_lower == "healscale") {
		healscale = Strings::ToFloat(value);
		return;
	}
	else if (stat_lower == "spellscale") {
		spellscale = Strings::ToFloat(value);
		return;
	}
	else if (stat_lower == "npc_spells_id") {
		AI_AddNPCSpells(Strings::ToInt(value));
		return;
	}
	else if (stat_lower == "npc_spells_effects_id") {
		AI_AddNPCSpellsEffects(Strings::ToInt(value));
		CalcBonuses();
		return;
	}
	else if (stat_lower == "heroic_strikethrough") {
		heroic_strikethrough = Strings::ToInt(value);
		return;
	}
	else if (stat_lower == "keeps_sold_items") {
		SetKeepsSoldItems(Strings::ToBool(value));
		return;
	}
}

float NPC::GetNPCStat(const std::string& stat)
{

	if (auto stat_lower = Strings::ToLower(stat); stat_lower == "ac") {
		return AC;
	}
	else if (stat_lower == "str") {
		return STR;
	}
	else if (stat_lower == "sta") {
		return STA;
	}
	else if (stat_lower == "agi") {
		return AGI;
	}
	else if (stat_lower == "dex") {
		return DEX;
	}
	else if (stat_lower == "wis") {
		return WIS;
	}
	else if (stat_lower == "int" || stat_lower == "_int") {
		return INT;
	}
	else if (stat_lower == "cha") {
		return CHA;
	}
	else if (stat_lower == "max_hp") {
		return base_hp;
	}
	else if (stat_lower == "max_mana") {
		return npc_mana;
	}
	else if (stat_lower == "mr") {
		return MR;
	}
	else if (stat_lower == "fr") {
		return FR;
	}
	else if (stat_lower == "cr") {
		return CR;
	}
	else if (stat_lower == "cor") {
		return Corrup;
	}
	else if (stat_lower == "phr") {
		return PhR;
	}
	else if (stat_lower == "pr") {
		return PR;
	}
	else if (stat_lower == "dr") {
		return DR;
	}
	else if (stat_lower == "runspeed") {
		return runspeed;
	}
	else if (stat_lower == "attack_speed") {
		return attack_speed;
	}
	else if (stat_lower == "attack_delay") {
		return attack_delay;
	}
	else if (stat_lower == "atk") {
		return ATK;
	}
	else if (stat_lower == "accuracy") {
		return accuracy_rating;
	}
	else if (stat_lower == "avoidance") {
		return avoidance_rating;
	}
	else if (stat_lower == "trackable") {
		return trackable;
	}
	else if (stat_lower == "min_hit") {
		return min_dmg;
	}
	else if (stat_lower == "max_hit") {
		return max_dmg;
	}
	else if (stat_lower == "attack_count") {
		return attack_count;
	}
	else if (stat_lower == "see_invis") {
		return see_invis;
	}
	else if (stat_lower == "see_invis_undead") {
		return see_invis_undead;
	}
	else if (stat_lower == "see_hide") {
		return see_hide;
	}
	else if (stat_lower == "see_improved_hide") {
		return see_improved_hide;
	}
	else if (stat_lower == "hp_regen") {
		return hp_regen;
	}
	else if (stat_lower == "hp_regen_per_second") {
		return hp_regen_per_second;
	}
	else if (stat_lower == "mana_regen") {
		return mana_regen;
	}
	else if (stat_lower == "level") {
		return GetOrigLevel();
	}
	else if (stat_lower == "aggro") {
		return pAggroRange;
	}
	else if (stat_lower == "assist") {
		return pAssistRange;
	}
	else if (stat_lower == "slow_mitigation") {
		return slow_mitigation;
	}
	else if (stat_lower == "loottable_id") {
		return m_loottable_id;
	}
	else if (stat_lower == "healscale") {
		return healscale;
	}
	else if (stat_lower == "spellscale") {
		return spellscale;
	}
	else if (stat_lower == "npc_spells_id") {
		return npc_spells_id;
	}
	else if (stat_lower == "npc_spells_effects_id") {
		return npc_spells_effects_id;
	}
	else if (stat_lower == "heroic_strikethrough") {
		return heroic_strikethrough;
	}
	else if (stat_lower == "keeps_sold_items") {
		return keeps_sold_items;
	}
	//default values
	else if (stat_lower == "default_ac") {
		return default_ac;
	}
	else if (stat_lower == "default_min_hit") {
		return default_min_dmg;
	}
	else if (stat_lower == "default_max_hit") {
		return default_max_dmg;
	}
	else if (stat_lower == "default_attack_delay") {
		return default_attack_delay;
	}
	else if (stat_lower == "default_accuracy") {
		return default_accuracy_rating;
	}
	else if (stat_lower == "default_avoidance") {
		return default_avoidance_rating;
	}
	else if (stat_lower == "default_atk") {
		return default_atk;
	}

	return 0.0f;
}

void NPC::LevelScale() {

	uint8 random_level = (zone->random.Int(level, maxlevel));

	float scaling = (((random_level / (float)level) - 1) * (scalerate / 100.0f));

	if (RuleB(NPC, NewLevelScaling)) {
		if (scalerate == 0 || maxlevel <= 25) {
			// Don't add HP to dynamically scaled NPCs since this will be calculated later
			if (max_hp > 0 || m_skip_auto_scale)
			{
				// pre-pop seems to scale by 20 HP increments while newer by 100
				// We also don't want 100 increments on newer noobie zones, check level
				if (zone->GetZoneID() < 200 || level < 48) {
					max_hp += (random_level - level) * 20;
					base_hp += (random_level - level) * 20;
				} else {
					max_hp += (random_level - level) * 100;
					base_hp += (random_level - level) * 100;
				}

				current_hp = max_hp;
			}

			// Don't add max_dmg to dynamically scaled NPCs since this will be calculated later
			if (max_dmg > 0 || m_skip_auto_scale)
			{
				max_dmg += (random_level - level) * 2;
			}
		} else {
			uint8 scale_adjust = 1;

			base_hp += (int64)(base_hp * scaling);
			max_hp += (int64)(max_hp * scaling);
			current_hp = max_hp;

			if (max_dmg) {
				max_dmg += (int64)(max_dmg * scaling / scale_adjust);
				min_dmg += (int64)(min_dmg * scaling / scale_adjust);
			}

			STR += (int)(STR * scaling / scale_adjust);
			STA += (int)(STA * scaling / scale_adjust);
			AGI += (int)(AGI * scaling / scale_adjust);
			DEX += (int)(DEX * scaling / scale_adjust);
			INT += (int)(INT * scaling / scale_adjust);
			WIS += (int)(WIS * scaling / scale_adjust);
			CHA += (int)(CHA * scaling / scale_adjust);
			if (MR)
				MR += (int)(MR * scaling / scale_adjust);
			if (CR)
				CR += (int)(CR * scaling / scale_adjust);
			if (DR)
				DR += (int)(DR * scaling / scale_adjust);
			if (FR)
				FR += (int)(FR * scaling / scale_adjust);
			if (PR)
				PR += (int)(PR * scaling / scale_adjust);
		}
	} else {
		// Compensate for scale rates at low levels so they don't add too much
		uint8 scale_adjust = 1;
		if(level > 0 && level <= 5)
			scale_adjust = 10;
		if(level > 5 && level <= 10)
			scale_adjust = 5;
		if(level > 10 && level <= 15)
			scale_adjust = 3;
		if(level > 15 && level <= 25)
			scale_adjust = 2;

		AC += (int)(AC * scaling);
		ATK += (int)(ATK * scaling);
		base_hp += (int64)(base_hp * scaling);
		max_hp += (int64)(max_hp * scaling);
		current_hp = max_hp;
		STR += (int)(STR * scaling / scale_adjust);
		STA += (int)(STA * scaling / scale_adjust);
		AGI += (int)(AGI * scaling / scale_adjust);
		DEX += (int)(DEX * scaling / scale_adjust);
		INT += (int)(INT * scaling / scale_adjust);
		WIS += (int)(WIS * scaling / scale_adjust);
		CHA += (int)(CHA * scaling / scale_adjust);
		if (MR)
			MR += (int)(MR * scaling / scale_adjust);
		if (CR)
			CR += (int)(CR * scaling / scale_adjust);
		if (DR)
			DR += (int)(DR * scaling / scale_adjust);
		if (FR)
			FR += (int)(FR * scaling / scale_adjust);
		if (PR)
			PR += (int)(PR * scaling / scale_adjust);

		if (max_dmg)
		{
			max_dmg += (int64)(max_dmg * scaling / scale_adjust);
			min_dmg += (int64)(min_dmg * scaling / scale_adjust);
		}

	}
	level = random_level;

}

uint32 NPC::GetSpawnPointID() const
{
	return respawn2 ? respawn2->GetID() : 0;
}

void NPC::NPCSlotTexture(uint8 slot, uint32 texture)
{
	if (slot == EQ::textures::TextureSlot::weaponPrimary) {
		d_melee_texture1 = texture;
	} else if (slot == EQ::textures::TextureSlot::weaponSecondary) {
		d_melee_texture2 = texture;
	} else {
		// Reserved for texturing individual armor slots
	}
}

uint32 NPC::GetSwarmOwner()
{
	if(GetSwarmInfo() != nullptr)
	{
		return GetSwarmInfo()->owner_id;
	}
	return 0;
}

uint32 NPC::GetSwarmTarget()
{
	if(GetSwarmInfo() != nullptr)
	{
		return GetSwarmInfo()->target;
	}
	return 0;
}

void NPC::SetSwarmTarget(int target_id)
{
	if(GetSwarmInfo() != nullptr)
	{
		GetSwarmInfo()->target = target_id;
	}
}

int64 NPC::CalcMaxMana()
{
	if (npc_mana == 0) {
		if (IsIntelligenceCasterClass()) {
			max_mana = (((GetINT() / 2) + 1) * GetLevel()) + spellbonuses.Mana + itembonuses.Mana;
		} else if (IsWisdomCasterClass()) {
			max_mana = (((GetWIS() / 2) + 1) * GetLevel()) + spellbonuses.Mana + itembonuses.Mana;
		} else {
			max_mana = 0;
		}

		if (max_mana < 0) {
			max_mana = 0;
		}

		return max_mana;
	} else {
		if (IsIntelligenceCasterClass()) {
			max_mana = npc_mana + spellbonuses.Mana + itembonuses.Mana;
		} else if (IsWisdomCasterClass()) {
			max_mana = npc_mana + spellbonuses.Mana + itembonuses.Mana;
		} else {
			max_mana = 0;
		}

		if (max_mana < 0) {
			max_mana = 0;
		}

		return max_mana;
	}
}

void NPC::SignalNPC(int _signal_id)
{
	signal_q.push_back(_signal_id);
}

void NPC::SendPayload(int payload_id, std::string payload_value)
{
	if (parse->HasQuestSub(GetNPCTypeID(), EVENT_PAYLOAD)) {
		const auto& export_string = fmt::format("{} {}", payload_id, payload_value);

		parse->EventNPC(EVENT_PAYLOAD, this, nullptr, export_string, 0);
	}
}

NPC_Emote_Struct* NPC::GetNPCEmote(uint32 emote_id, uint8 event_) {
	std::vector<NPC_Emote_Struct*> emotes;

	for (auto& e : zone->npc_emote_list) {
		if (e->emoteid == emote_id && e->event_ == event_) {
			emotes.emplace_back(e);
		}
	}

	if (emotes.empty()) {
		return nullptr;
	} else if (emotes.size() == 1) {
		return emotes.front();
	}

	const int index = zone->random.Roll0(emotes.size());

	return emotes[index];
}

void NPC::DoNPCEmote(uint8 event_, uint32 emote_id, Mob* t)
{
	if (!emote_id) {
		return;
	}

	const auto& e = GetNPCEmote(emote_id, event_);
	if (!e) {
		return;
	}

	std::string processed = e->text;

	// Mob Variables
	Strings::FindReplace(processed, "$mname", GetCleanName());
	Strings::FindReplace(processed, "$mracep", GetRacePlural());
	Strings::FindReplace(processed, "$mrace", GetPlayerRaceName(GetRace()));
	Strings::FindReplace(processed, "$mclass", GetClassIDName(GetClass()));
	Strings::FindReplace(processed, "$mclassp", GetClassPlural());

	// Target Variables
	Strings::FindReplace(processed, "$name", t ? t->GetCleanName() : "foe");
	Strings::FindReplace(processed, "$class", t ? GetClassIDName(t->GetClass()) : "class");
	Strings::FindReplace(processed, "$classp", t ? t->GetClassPlural() : "classes");
	Strings::FindReplace(processed, "$race", t ? GetPlayerRaceName(t->GetRace()) : "race");
	Strings::FindReplace(processed, "$racep", t ? t->GetRacePlural() : "races");

	if (emoteid == e->emoteid) {
		if (event_ == EQ::constants::EmoteEventTypes::Hailed && t) {
			DoQuestPause(t);
		}

		if (e->type == EQ::constants::EmoteTypes::Say) {
			Say(processed.c_str());
		} else if (e->type == EQ::constants::EmoteTypes::Emote) {
			Emote(processed.c_str());
		} else if (e->type == EQ::constants::EmoteTypes::Shout) {
			Shout(processed.c_str());
		} else if (e->type == EQ::constants::EmoteTypes::Proximity) {
			entity_list.MessageCloseString(
				this,
				true,
				200,
				Chat::NPCQuestSay,
				GENERIC_STRING,
				processed.c_str()
			);
		}
	}
}

bool NPC::CanTalk()
{
	switch (GetRace()) {
		case Race::Human:
		case Race::Barbarian:
		case Race::Erudite:
		case Race::WoodElf:
		case Race::HighElf:
		case Race::DarkElf:
		case Race::HalfElf:
		case Race::Dwarf:
		case Race::Troll:
		case Race::Ogre:
		case Race::Halfling:
		case Race::Gnome:
		case Race::Werewolf:
		case Race::Brownie:
		case Race::Centaur:
		case Race::Giant:
		case Race::Trakanon:
		case Race::VenrilSathir:
		case Race::Kerran:
		case Race::Fairy:
		case Race::Ghost:
		case Race::Gnoll:
		case Race::Goblin:
		case Race::FreeportGuard:
		case Race::LavaDragon:
		case Race::LizardMan:
		case Race::Minotaur:
		case Race::Orc:
		case Race::HumanBeggar:
		case Race::Pixie:
		case Race::Drachnid:
		case Race::SolusekRo:
		case Race::Tunare:
		case Race::Treant:
		case Race::Vampire:
		case Race::StatueOfRallosZek:
		case Race::HighpassCitizen:
		case Race::Zombie:
		case Race::QeynosCitizen:
		case Race::NeriakCitizen:
		case Race::EruditeCitizen:
		case Race::Bixie:
		case Race::RivervaleCitizen:
		case Race::Scarecrow:
		case Race::Sphinx:
		case Race::HalasCitizen:
		case Race::GrobbCitizen:
		case Race::OggokCitizen:
		case Race::KaladimCitizen:
		case Race::CazicThule:
		case Race::ElfVampire:
		case Race::Denizen:
		case Race::Efreeti:
		case Race::PhinigelAutropos:
		case Race::Mermaid:
		case Race::Harpy:
		case Race::Fayguard:
		case Race::Innoruuk:
		case Race::Djinn:
		case Race::InvisibleMan:
		case Race::Iksar:
		case Race::VahShir:
		case Race::Sarnak:
		case Race::Xalgoz:
		case Race::Yeti:
		case Race::IksarCitizen:
		case Race::ForestGiant:
		case Race::Burynai:
		case Race::Erollisi:
		case Race::Tribunal:
		case Race::Bertoxxulous:
		case Race::Bristlebane:
		case Race::Ratman:
		case Race::Coldain:
		case Race::VeliousDragon:
		case Race::Siren:
		case Race::FrostGiant:
		case Race::StormGiant:
		case Race::BlackAndWhiteDragon:
		case Race::GhostDragon:
		case Race::PrismaticDragon:
		case Race::Grimling:
		case Race::KhatiSha:
		case Race::Vampire2:
		case Race::Shissar:
		case Race::VampireVolatalis:
		case Race::Shadel:
		case Race::Netherbian:
		case Race::Akhevan:
		case Race::Wretch:
		case Race::LordInquisitorSeru:
		case Race::VahShirKing:
		case Race::VahShirGuard:
		case Race::TeleportMan:
		case Race::Werewolf2:
		case Race::Nymph:
		case Race::Dryad:
		case Race::Treant2:
		case Race::TarewMarr:
		case Race::SolusekRo2:
		case Race::GuardOfJustice:
		case Race::SolusekRoGuard:
		case Race::BertoxxulousNew:
		case Race::TribunalNew:
		case Race::TerrisThule:
		case Race::KnightOfPestilence:
		case Race::Lepertoloth:
		case Race::Pusling:
		case Race::WaterMephit:
		case Race::NightmareGoblin:
		case Race::Karana:
		case Race::Saryrn:
		case Race::FenninRo:
		case Race::SoulDevourer:
		case Race::NewRallosZek:
		case Race::VallonZek:
		case Race::TallonZek:
		case Race::AirMephit:
		case Race::EarthMephit:
		case Race::FireMephit:
		case Race::NightmareMephit:
		case Race::Zebuxoruk:
		case Race::MithanielMarr:
		case Race::UndeadKnight:
		case Race::Rathe:
		case Race::Xegony:
		case Race::Fiend:
		case Race::Quarm:
		case Race::Efreeti2:
		case Race::Valorian2:
		case Race::AnimatedArmor:
		case Race::UndeadFootman:
		case Race::RallosOgre:
		case Race::Froglok2:
		case Race::TrollCrewMember:
		case Race::PirateDeckhand:
		case Race::BrokenSkullPirate:
		case Race::PirateGhost:
		case Race::OneArmedPirate:
		case Race::SpiritmasterNadox:
		case Race::BrokenSkullTaskmaster:
		case Race::GnomePirate:
		case Race::DarkElfPirate:
		case Race::OgrePirate:
		case Race::HumanPirate:
		case Race::EruditePirate:
		case Race::UndeadVampire:
		case Race::Vampire3:
		case Race::RujarkianOrc:
		case Race::BoneGolem:
		case Race::SandElf:
		case Race::MasterVampire:
		case Race::MasterOrc:
		case Race::Mummy:
		case Race::NewGoblin:
		case Race::Nihil:
		case Race::Trusik:
		case Race::Ukun:
		case Race::Ixt:
		case Race::Ikaav:
		case Race::Aneuk:
		case Race::Kyv:
		case Race::Noc:
		case Race::Ratuk:
		case Race::Huvul:
		case Race::Mastruq:
		case Race::MataMuram:
		case Race::Succubus:
		case Race::Pyrilen:
		case Race::Dragorn:
		case Race::Gelidran:
		case Race::Minotaur2:
		case Race::CrystalShard:
		case Race::Goblin2:
		case Race::Giant2:
		case Race::Orc2:
		case Race::Werewolf3:
		case Race::Shiliskin:
		case Race::Minotaur3:
		case Race::Fairy2:
		case Race::Bolvirk:
		case Race::Elddar:
		case Race::ForestGiant2:
		case Race::BoneGolem2:
		case Race::Scrykin:
		case Race::Treant3:
		case Race::Vampire4:
		case Race::AyonaeRo:
		case Race::SullonZek:
		case Race::Bixie2:
		case Race::Centaur2:
		case Race::Drakkin:
		case Race::Giant3:
		case Race::Gnoll2:
		case Race::GiantShade:
		case Race::Harpy2:
		case Race::Satyr:
		case Race::Dynleth:
		case Race::Kedge:
		case Race::Kerran2:
		case Race::Shissar2:
		case Race::Siren2:
		case Race::Sphinx2:
		case Race::Human2:
		case Race::Brownie2:
		case Race::Exoskeleton:
		case Race::Minotaur4:
		case Race::Scarecrow2:
		case Race::Wereorc:
		case Race::ElvenGhost:
		case Race::HumanGhost:
		case Race::Burynai2:
		case Race::Dracolich:
		case Race::IksarGhost:
		case Race::Mephit:
		case Race::Sarnak2:
		case Race::Gnoll3:
		case Race::GodOfDiscord:
		case Race::Ogre2:
		case Race::Giant4:
		case Race::Apexus:
		case Race::Bellikos:
		case Race::BrellsFirstCreation:
		case Race::Brell:
		case Race::Coldain2:
		case Race::Coldain3:
		case Race::Telmira:
		case Race::MorellThule:
		case Race::Amygdalan:
		case Race::Sandman:
		case Race::RoyalGuard:
		case Race::CazicThule2:
		case Race::Erudite2:
		case Race::Alaran:
		case Race::AlaranGhost:
		case Race::Ratman2:
		case Race::Akheva:
		case Race::Luclin:
		case Race::Luclin2:
		case Race::Luclin3:
		case Race::Luclin4:
			return true;
		default:
			return false;
	}
}

//this is called with 'this' as the mob being looked at, and
//iOther the mob who is doing the looking. It should figure out
//what iOther thinks about 'this'
FACTION_VALUE NPC::GetReverseFactionCon(Mob* iOther) {
	iOther = iOther->GetOwnerOrSelf();
	int primaryFaction= iOther->GetPrimaryFaction();

	//I am pretty sure that this special faction call is backwards
	//and should be iOther->GetSpecialFactionCon(this)
	if (primaryFaction < 0)
		return GetSpecialFactionCon(iOther);

	if (primaryFaction == 0)
		return FACTION_INDIFFERENTLY;

	//if we are a pet, use our owner's faction stuff
	Mob *own = GetOwner();
	if (own != nullptr)
		return own->GetReverseFactionCon(iOther);

	//make sure iOther is an npc
	//also, if we dont have a faction, then they arnt gunna think anything of us either
	if(!iOther->IsNPC() || GetPrimaryFaction() == 0)
		return(FACTION_INDIFFERENTLY);

	//if we get here, iOther is an NPC too

	//otherwise, employ the npc faction stuff
	//so we need to look at iOther's faction table to see
	//what iOther thinks about our primary faction
	return(iOther->CastToNPC()->CheckNPCFactionAlly(GetPrimaryFaction()));
}

//Look through our faction list and return a faction con based
//on the npc_value for the other person's primary faction in our list.
FACTION_VALUE NPC::CheckNPCFactionAlly(int32 other_faction)
{
	for (const auto& e : faction_list) {
		if (e.faction_id == other_faction) {
			if (e.npc_value > 0) {
				return FACTION_ALLY;
			} else if (e.npc_value < 0) {
				return FACTION_SCOWLS;
			} else {
				return FACTION_INDIFFERENTLY;
			}
		}
	}

	// I believe that the assumption is, barring no entry in npc_faction_entries
	// that two npcs on like faction con ally to each other.  This catches cases
	// where an npc is on a faction but has no hits (hence no entry in
	// npc_faction_entries).

	if (GetPrimaryFaction() == other_faction) {
		return FACTION_ALLY;
	} else {
		return FACTION_INDIFFERENTLY;
	}
}

bool NPC::IsFactionListAlly(uint32 other_faction)
{
	return CheckNPCFactionAlly(other_faction) == FACTION_ALLY;
}

int NPC::GetScore()
{
    int lv = std::min(70, (int)GetLevel());
    int basedmg = (lv*2)*(1+(lv / 100)) - (lv / 2);
    int minx = 0;
    int64 basehp = 0;
    int hpcontrib = 0;
    int dmgcontrib = 0;
    int spccontrib = 0;
    int64 hp = GetMaxHP();
    int mindmg = min_dmg;
    int maxdmg = max_dmg;
    int final;

    if(lv < 46)
    {
		minx = static_cast<int> (ceil( ((lv - (lv / 10.0)) - 1.0) ));
		basehp = (lv * 10) + (lv * lv);
	}
	else
	{
		minx = static_cast<int> (ceil( ((lv - (lv / 10.0)) - 1.0) - (( lv - 45.0 ) / 2.0) ));
        basehp = (lv * 10) + ((lv * lv) * 4);
    }

    if(hp > basehp)
    {
        hpcontrib = static_cast<int> (((hp / static_cast<float> (basehp)) * 1.5));
        if(hpcontrib > 5) { hpcontrib = 5; }

        if(maxdmg > basedmg)
        {
            dmgcontrib = static_cast<int> (ceil( ((maxdmg / basedmg) * 1.5) ));
        }

        if(HasNPCSpecialAtk("E")) { spccontrib++; }    //Enrage
        if(HasNPCSpecialAtk("F")) { spccontrib++; }    //Flurry
        if(HasNPCSpecialAtk("R")) { spccontrib++; }    //Rampage
        if(HasNPCSpecialAtk("r")) { spccontrib++; }    //Area Rampage
        if(HasNPCSpecialAtk("S")) { spccontrib++; }    //Summon
        if(HasNPCSpecialAtk("T")) { spccontrib += 2; } //Triple
        if(HasNPCSpecialAtk("Q")) { spccontrib += 3; } //Quad
        if(HasNPCSpecialAtk("U")) { spccontrib += 5; } //SpecialAbility::SlowImmunity
        if(HasNPCSpecialAtk("L")) { spccontrib++; }    //Innate Dual Wield
    }

    if(npc_spells_id > 12)
	{
        if(lv < 16)
            spccontrib++;
        else
            spccontrib += static_cast<int> (floor(lv/15.0));
    }

    final = minx + hpcontrib + dmgcontrib + spccontrib;
    final = std::max(1, final);
    final = std::min(100, final);
    return(final);
}

uint32 NPC::GetSpawnKillCount()
{
	uint32 sid = GetSpawnPointID();

	if(sid > 0)
	{
		return(zone->GetSpawnKillCount(sid));
	}

	return(0);
}

void NPC::DoQuestPause(Mob* m)
{
	if (!m) {
		return;
	}

	if (IsMoving() && !IsOnHatelist(m)) {
		PauseWandering(RuleI(NPC, SayPauseTimeInSec));

		if (FacesTarget() && !m->sneaking) {
			FaceTarget(m);
		}
	} else if (!IsMoving()) {
		if (
			FacesTarget() &&
			!m->sneaking &&
			GetAppearance() != eaSitting &&
			GetAppearance() != eaDead
		) {
			FaceTarget(m);
		}
	}
}

void NPC::ChangeLastName(std::string last_name)
{
	auto outapp = new EQApplicationPacket(OP_GMLastName, sizeof(GMLastName_Struct));
	auto gmn = (GMLastName_Struct*) outapp->pBuffer;

	strn0cpy(gmn->name, GetName(), sizeof(gmn->name));
	strn0cpy(gmn->gmname, GetName(), sizeof(gmn->gmname));
	strn0cpy(gmn->lastname, last_name.c_str(), sizeof(gmn->lastname));

	gmn->unknown[0] = 1;
	gmn->unknown[1] = 1;
	gmn->unknown[2] = 1;
	gmn->unknown[3] = 1;

	entity_list.QueueClients(this, outapp, false);

	safe_delete(outapp);
}

void NPC::ClearLastName()
{
	std::string empty;
	ChangeLastName(empty);
}

void NPC::DepopSwarmPets()
{
	if (GetSwarmInfo()) {
		if (GetSwarmInfo()->duration->Check(false)){
			Mob* owner = entity_list.GetMobID(GetSwarmInfo()->owner_id);
			if (owner) {
				owner->SetTempPetCount(owner->GetTempPetCount() - 1);
			}
			Depop();
			return;
		}
	}
}

void NPC::ModifyStatsOnCharm(bool remove_charm, Mob* charmer)
{
	if (!remove_charm && parse->HasQuestSub(GetNPCTypeID(), EVENT_CHARM_START)) {
		parse->EventNPC(EVENT_CHARM_START, this, charmer, "", 0);
	} else if (remove_charm && parse->HasQuestSub(GetNPCTypeID(), EVENT_CHARM_END)) {
		parse->EventNPC(EVENT_CHARM_END, this, charmer, "", 0);
	}

	const int new_ac               = remove_charm ? default_ac : charm_ac;
	const int new_attack_delay     = remove_charm ? default_attack_delay : charm_attack_delay;
	const int new_accuracy_rating  = remove_charm ? default_accuracy_rating : charm_accuracy_rating;
	const int new_avoidance_rating = remove_charm ? default_avoidance_rating : charm_avoidance_rating;
	const int new_atk              = remove_charm ? default_atk : charm_atk;
	const int new_min_dmg          = remove_charm ? default_min_dmg : charm_min_dmg;
	const int new_max_dmg          = remove_charm ? default_max_dmg : charm_max_dmg;

	if (new_ac) {
		AC = new_ac;
	}

	if (new_attack_delay) {
		attack_delay = new_attack_delay;
	}

	if (new_accuracy_rating) {
		accuracy_rating = new_accuracy_rating;
	}

	if (new_avoidance_rating) {
		avoidance_rating = new_avoidance_rating;
	}

	if (new_atk) {
		ATK = new_atk;
	}

	if (new_min_dmg || new_max_dmg) {
		base_damage = std::round((new_max_dmg - new_min_dmg) / 1.9);
		min_damage  = new_min_dmg - std::round(base_damage / 10.0);
	}

	if (RuleB(Spells, CharmDisablesSpecialAbilities)) {
		if (remove_charm) {
			ProcessSpecialAbilities(default_special_abilities);
		} else {
			ClearSpecialAbilities();
		}
	}

	SetAttackTimer();
	CalcAC();
}

uint16 NPC::GetMeleeTexture1() const
{
	return d_melee_texture1;
}

uint16 NPC::GetMeleeTexture2() const
{
	return d_melee_texture2;
}

float NPC::GetProximityMinX()
{
	return proximity->min_x;
}

float NPC::GetProximityMaxX()
{
	return proximity->max_x;
}

float NPC::GetProximityMinY()
{
	return proximity->min_y;
}

float NPC::GetProximityMaxY()
{
	return proximity->max_y;
}

float NPC::GetProximityMinZ()
{
	return proximity->min_z;
}

float NPC::GetProximityMaxZ()
{
	return proximity->max_z;
}

bool NPC::IsProximitySet()
{
	if (proximity && proximity->proximity_set) {
		return proximity->proximity_set;
	}

	return false;
}

/**
 * @param box_size
 * @param move_distance
 * @param move_delay
 */
void NPC::SetSimpleRoamBox(float box_size, float move_distance, int move_delay)
{
	AI_SetRoambox(
		(move_distance != 0 ? move_distance : box_size / 2),
		GetX() + box_size,
		GetX() - box_size,
		GetY() + box_size,
		GetY() - box_size,
		move_delay
	);
}

/**
 * @param caster
 * @param chance
 * @param cast_range
 * @param spell_types
 * @return
 */
bool NPC::AICheckCloseBeneficialSpells(
	NPC *caster,
	uint8 chance,
	float cast_range,
	uint32 spell_types
)
{
	if((spell_types & SPELL_TYPES_DETRIMENTAL) != 0) {
		LogError("Detrimental spells requested from AICheckCloseBeneficialSpells!");
		return false;
	}

	if (!caster) {
		return false;
	}

	if (!caster->AI_HasSpells()) {
		return false;
	}

	if (caster->GetSpecialAbility(SpecialAbility::NoBuffHealFriends)) {
		return false;
	}

	if (chance < 100) {
		uint8 tmp = zone->random.Int(0, 99);
		if (tmp >= chance) {
			return false;
		}
	}

	/**
	 * Indifferent
	 */
	if (caster->GetPrimaryFaction() == 0) {
		return false;
	}

	/**
	 * Check through close range mobs
	 */
	for (auto & close_mob : caster->GetCloseMobList(cast_range)) {
		Mob *mob = close_mob.second;
		if (!mob) {
			continue;
		}

		if (mob->IsClient()) {
			continue;
		}

		float distance = Distance(mob->GetPosition(), caster->GetPosition());
		if (distance > cast_range) {
			continue;
		}

		if (!mob->CheckLosFN(caster)) {
			continue;
		}

		if (mob->GetReverseFactionCon(caster) >= FACTION_KINDLY) {
			continue;
		}

		LogAICastBeneficialClose(
			"NPC [{}] Distance [{}] Cast Range [{}] Caster [{}]",
			mob->GetCleanName(),
			distance,
			cast_range,
			caster->GetCleanName()
		);

		if ((spell_types & SpellType_Buff) && !RuleB(NPC, BuffFriends)) {
			if (mob != caster) {
				spell_types = SpellType_Heal;
			}
		}

		if (caster->AICastSpell(mob, 100, spell_types)) {
			return true;
		}
	}

	return false;
}

/**
 * @param sender
 * @param attacker
 */
void NPC::AIYellForHelp(Mob *sender, Mob *attacker)
{
	LogAIYellForHelp("Mob[{}] Target[{}]",
		(sender == nullptr ? "NULL MOB" : GetCleanName()),
		(attacker == nullptr ? "NULL TARGET" : attacker->GetCleanName())
		);

	if (!sender || !attacker) {
		return;
	}

	/**
	 * If we dont have a faction set, we're gonna be indiff to everybody
	 */
	if (sender->GetPrimaryFaction() == 0) {
		LogAIYellForHelp("No Primary Faction");
		return;
	}

	if (sender->HasAssistAggro()) {
		LogAIYellForHelp("I have assist aggro");
		return;
	}

	LogAIYellForHelp(
		"NPC [{}] ID [{}] is starting to scan",
		GetCleanName(),
		GetID()
	);

	for (auto &close_mob: sender->GetCloseMobList()) {
		Mob *mob = close_mob.second;
		if (!mob) {
			continue;
		}

		float distance = DistanceSquared(m_Position, mob->GetPosition());

		if (mob->IsClient()) {
			continue;
		}

		float assist_range = (mob->GetAssistRange() * mob->GetAssistRange());

		// Implement optional sneak-pull
		if (RuleB(Combat, EnableSneakPull) && attacker->sneaking) {
			assist_range = RuleI(Combat, SneakPullAssistRange);
			if (attacker->IsClient()) {
				float clientx = attacker->GetX();
				float clienty = attacker->GetY();
				if (attacker->CastToClient()->BehindMob(mob, clientx, clienty)) {
					assist_range = 0;
				}
			}
		}

		if (distance > assist_range) {
			continue;
		}

		LogAIYellForHelpDetail(
			"NPC [{}] ID [{}] is scanning - checking against NPC [{}] range [{}] dist [{}] in_range [{}]",
			GetCleanName(),
			GetID(),
			mob->GetCleanName(),
			assist_range,
			distance,
			(distance < assist_range)
		);

		if (mob->CheckAggro(attacker)) {
			continue;
		}

		if (sender->NPCAssistCap() >= RuleI(Combat, NPCAssistCap)) {
			break;
		}

		if (
			mob != sender
			&& mob != attacker
			&& mob->GetPrimaryFaction() != 0
			&& !mob->IsEngaged()
			&& ((!mob->IsPet()) || (mob->IsPet() && mob->GetOwner() && !mob->GetOwner()->IsOfClientBot()))
			) {

			/**
			 * if they are in range, make sure we are not green...
			 * then jump in if they are our friend
			 */
			if (mob->GetLevel() >= 50 || mob->AlwaysAggro() || attacker->GetLevelCon(mob->GetLevel()) != ConsiderColor::Gray) {
				if (mob->GetPrimaryFaction() == sender->CastToNPC()->GetPrimaryFaction()) {
					const auto f = zone->GetNPCFaction(mob->CastToNPC()->GetNPCFactionID());
					if (f) {
						if (f->ignore_primary_assist) {
							continue; //Same faction and ignore primary assist
						}
					}
				}

				if (sender->GetReverseFactionCon(mob) <= FACTION_AMIABLY) {
					//attacking someone on same faction, or a friend
					//Father Nitwit: make sure we can see them.
					if (mob->CheckLosFN(sender)) {
						mob->AddToHateList(attacker, 25, 0, false);
						sender->AddAssistCap();

						LogAIYellForHelpDetail(
							"NPC [{}] is assisting [{}] against target [{}]",
							mob->GetCleanName(),
							GetCleanName(),
							attacker->GetCleanName()
						);
					}
				}
			}
		}
	}

}

void NPC::RecalculateSkills()
{
  	int r;
	for (r = 0; r <= EQ::skills::HIGHEST_SKILL; r++) {
		skills[r] = SkillCaps::Instance()->GetSkillCap(GetClass(), (EQ::skills::SkillType)r, level).cap;
	}

	// some overrides -- really we need to be able to set skills for mobs in the DB
	// There are some known low level SHM/BST pets that do not follow this, which supports
	// the theory of needing to be able to set skills for each mob separately
	if (!IsBot()) {
		if (level > 50) {
			skills[EQ::skills::SkillDoubleAttack] = 250;
			skills[EQ::skills::SkillDualWield] = 250;
		}
		else if (level > 3) {
			skills[EQ::skills::SkillDoubleAttack] = level * 5;
			skills[EQ::skills::SkillDualWield] = skills[EQ::skills::SkillDoubleAttack];
		}
		else {
			skills[EQ::skills::SkillDoubleAttack] = level * 5;
		}
	}
}

void NPC::ReloadSpells() {
	AI_AddNPCSpells(GetNPCSpellsID());
	AI_AddNPCSpellsEffects(GetNPCSpellsEffectsID());
}

void NPC::ScaleNPC(uint8 npc_level, bool always_scale, bool override_special_abilities) {
	if (GetLevel() != npc_level) {
		SetLevel(npc_level);
		RecalculateSkills();
		ReloadSpells();
	}

	npc_scale_manager->ResetNPCScaling(this);
	npc_scale_manager->ScaleNPC(this, always_scale, override_special_abilities);
}

bool NPC::IsGuard()
{
	switch (GetRace()) {
	case Race::FreeportGuard:
		if (GetTexture() == 1 || GetTexture() == 2)
			return true;
		break;
	case Race::IksarCitizen:
		if (GetTexture() == 1)
			return true;
		break;
	case Race::Felguard:
	case Race::Fayguard:
	case Race::VahShirGuard:
	case Race::QeynosCitizen:
	case Race::RivervaleCitizen:
	case Race::EruditeCitizen:
	case Race::HalasCitizen:
	case Race::NeriakCitizen:
	case Race::GrobbCitizen:
	case OGGOK_CITIZEN:
	case Race::KaladimCitizen:
		return true;
	default:
		break;
	}
	if (GetPrimaryFaction() == DB_FACTION_GEM_CHOPPERS || GetPrimaryFaction() == DB_FACTION_HERETICS || GetPrimaryFaction() == DB_FACTION_KING_AKANON) { //these 3 factions of guards use player races instead of their own races so we must define them by faction.
		return true;
	}
	return false;
}

std::vector<int> NPC::GetLootList() {
	std::vector<int> npc_items;
	for (auto current_item  = m_loot_items.begin(); current_item != m_loot_items.end(); ++current_item) {
		LootItem * loot_item = *current_item;
		if (!loot_item) {
			LogError("NPC::GetLootList() - ItemList error, null item");
			continue;
		}

		if (std::find(npc_items.begin(), npc_items.end(), loot_item->item_id) != npc_items.end()) {
			continue;
		}

		npc_items.push_back(loot_item->item_id);
	}
	return npc_items;
}

bool NPC::IsRecordLootStats() const
{
	return m_record_loot_stats;
}

void NPC::SetRecordLootStats(bool record_loot_stats)
{
	NPC::m_record_loot_stats = record_loot_stats;
}

const std::vector<uint32> &NPC::GetRolledItems() const
{
	return m_rolled_items;
}

int NPC::GetRolledItemCount(uint32 item_id)
{
	int rolled_count = 0;
	for (auto &e: m_rolled_items) {
		if (item_id == e) {
			rolled_count++;
		}
	}

	return rolled_count;
}

void NPC::SendPositionToClients()
{
	static EQApplicationPacket p(OP_ClientUpdate, sizeof(PlayerPositionUpdateServer_Struct));
	auto      *s = (PlayerPositionUpdateServer_Struct *) p.pBuffer;
	for (auto &c: entity_list.GetClientList()) {
		MakeSpawnUpdate(s);
		c.second->QueuePacket(&p, false);
	}
}

void NPC::HandleRoambox()
{
	bool has_arrived = GetCWP() == EQ::WaypointStatus::RoamBoxPauseInProgress && !IsMoving();
	if (has_arrived) {
		int roambox_move_delay = EQ::ClampLower(GetRoamboxDelay(), GetRoamboxMinDelay());
		int move_delay_max     = (roambox_move_delay > 0 ? roambox_move_delay : (int) GetRoamboxMinDelay() * 4);
		int random_timer       = RandomTimer(
			GetRoamboxMinDelay(),
			move_delay_max
		);

		LogNPCRoamBoxDetail(
			"({}) random_timer [{}] roambox_move_delay [{}] move_min [{}] move_max [{}]",
			GetCleanName(),
			random_timer,
			roambox_move_delay,
			(int) GetRoamboxMinDelay(),
			move_delay_max
		);

		time_until_can_move = Timer::GetCurrentTime() + random_timer;
		SetCurrentWP(0);
		return;
	}

	bool ready_to_set_new_destination = !IsMoving() && time_until_can_move < Timer::GetCurrentTime();
	if (ready_to_set_new_destination) {
		// make several attempts to find a valid next move in the box
		bool can_path = false;
		for (int i = 0; i < 10; i++) {
			auto move_x      = static_cast<float>(zone->random.Real(-m_roambox.distance, m_roambox.distance));
			auto move_y      = static_cast<float>(zone->random.Real(-m_roambox.distance, m_roambox.distance));
			auto requested_x = EQ::Clamp((GetX() + move_x), m_roambox.min_x, m_roambox.max_x);
			auto requested_y = EQ::Clamp((GetY() + move_y), m_roambox.min_y, m_roambox.max_y);
			auto requested_z = GetGroundZ(requested_x, requested_y);

			if (std::abs(requested_z - GetZ()) > 100) {
				LogNPCRoamBox("[{}] | Failed to find reasonable ground [{}]", GetCleanName(), i);
				continue;
			}

			std::vector<float> heights = {0, 250, -250};
			for (auto &h: heights) {
				if (CanPathTo(requested_x, requested_y, requested_z + h)) {
					LogNPCRoamBox("[{}] Found line of sight to path attempt [{}] at height [{}]", GetCleanName(), i, h);
					can_path = true;
					break;
				}
			}

			if (!can_path) {
				LogNPCRoamBox("[{}] | Failed line of sight to path attempt [{}]", GetCleanName(), i);
				continue;
			}

			m_roambox.dest_x = requested_x;
			m_roambox.dest_y = requested_y;

			/**
			 * If our roambox was configured with large distances, chances of hitting the min or max end of
			 * the clamp is high, this causes NPC's to gather on the border of a box, to reduce clustering
			 * either lower the roambox distance or the code will do a simple random between min - max when it
			 * hits the min or max of the clamp
			 */
			if (m_roambox.dest_x == m_roambox.min_x || m_roambox.dest_x == m_roambox.max_x) {
				m_roambox.dest_x = static_cast<float>(zone->random.Real(m_roambox.min_x, m_roambox.max_x));
			}

			if (m_roambox.dest_y == m_roambox.min_y || m_roambox.dest_y == m_roambox.max_y) {
				m_roambox.dest_y = static_cast<float>(zone->random.Real(m_roambox.min_y, m_roambox.max_y));
			}

			// If mob was not spawned in water, let's not randomly roam them into water
			// if the roam box was sloppily configured
			if (!GetWasSpawnedInWater()) {
				m_roambox.dest_z = GetGroundZ(m_roambox.dest_x, m_roambox.dest_y);
				if (zone->HasMap() && zone->HasWaterMap()) {
					auto position = glm::vec3(
						m_roambox.dest_x,
						m_roambox.dest_y,
						m_roambox.dest_z
					);

					// If someone brought us into water when we naturally wouldn't path there, return to spawn
					if (zone->watermap->InLiquid(position) && zone->watermap->InLiquid(m_Position)) {
						m_roambox.dest_x = m_SpawnPoint.x;
						m_roambox.dest_y = m_SpawnPoint.y;
					}

					if (zone->watermap->InLiquid(position)) {
						LogNPCRoamBoxDetail("[{}] | My destination is in water and I don't belong there!", GetCleanName());

						return;
					}
				}
			}
			else { // Mob was in water, make sure new spot is in water also
				m_roambox.dest_z = m_Position.z;
				auto position = glm::vec3(
					m_roambox.dest_x,
					m_roambox.dest_y,
					m_Position.z + 15
				);
				if (zone->HasWaterMap() && !zone->watermap->InLiquid(position)) {
					m_roambox.dest_x = m_SpawnPoint.x;
					m_roambox.dest_y = m_SpawnPoint.y;
					m_roambox.dest_z = m_SpawnPoint.z;
				}
			}

			LogNPCRoamBox(
				"[{}] | Pathing to [{}] [{}] [{}]",
				GetCleanName(),
				m_roambox.dest_x,
				m_roambox.dest_y,
				m_roambox.dest_z
			);

			LogNPCRoamBox(
				"NPC ({}) distance [{}] X (min/max) [{} / {}] Y (min/max) [{} / {}] | Dest x/y/z [{} / {} / {}]",
				GetCleanName(),
				m_roambox.distance,
				m_roambox.min_x,
				m_roambox.max_x,
				m_roambox.min_y,
				m_roambox.max_y,
				m_roambox.dest_x,
				m_roambox.dest_y,
				m_roambox.dest_z
			);

			if (can_path) {
				SetCurrentWP(EQ::WaypointStatus::RoamBoxPauseInProgress);
				NavigateTo(m_roambox.dest_x, m_roambox.dest_y, m_roambox.dest_z);
				return;
			}
		}

		// failed to find path, reset timer
		int roambox_move_delay = EQ::ClampLower(GetRoamboxDelay(), GetRoamboxMinDelay());
		int move_delay_max     = (roambox_move_delay > 0 ? roambox_move_delay : (int) GetRoamboxMinDelay() * 4);
		int random_timer       = RandomTimer(
			GetRoamboxMinDelay(),
			move_delay_max
		);
		time_until_can_move = Timer::GetCurrentTime() + random_timer;
	}

	return;
}

void NPC::SetTaunting(bool is_taunting) {
	taunting = is_taunting;

	// Only apply TauntTogglesPetTanking rules to pets/swarm pets of clients or bots.
	// NPC pets should never gain BeingAggroImmunity because that prevents other NPCs/pets from attacking them.
	bool is_client_bot_pet = (IsPet() && IsPetOwnerOfClientBot()) ||
	                         (GetSwarmInfo() && GetSwarmInfo()->GetOwner() && GetSwarmInfo()->GetOwner()->IsOfClientBot());

	if (is_client_bot_pet) {
		if (RuleB(Custom, TauntTogglesPetTanking)) {
			SetSpecialAbility(SpecialAbility::AllowedToTank, is_taunting);
			SetSpecialAbility(SpecialAbility::BeingAggroImmunity, !is_taunting);
			if (!is_taunting) {
				for (auto npc : entity_list.GetNPCList()) {
					npc.second->RemoveFromHateList(this);
				}
			}
		}
	}
}

bool NPC::CanPathTo(float x, float y, float z)
{
	PathfinderOptions opts;
	opts.smooth_path = true;
	opts.step_size   = RuleR(Pathing, NavmeshStepSize);
	opts.offset      = GetZOffset();
	opts.flags       = PathingNotDisabled ^ PathingZoneLine;

	bool partial = false;
	bool stuck   = false;
	auto route   = zone->pathing->FindPath(
		glm::vec3(GetX(), GetY(), GetZ()),
		glm::vec3(x, y, z),
		partial,
		stuck,
		opts
	);

	return !route.empty();
}

void NPC::DescribeSpecialAbilities(Client* c)
{
	if (!c) {
		return;
	}

	// These abilities are simple on/off flags
	static const std::vector<uint32> toggleable_special_abilities = {
		SpecialAbility::TripleAttack,
		SpecialAbility::QuadrupleAttack,
		SpecialAbility::DualWield,
		SpecialAbility::BaneAttack,
		SpecialAbility::MagicalAttack,
		SpecialAbility::SlowImmunity,
		SpecialAbility::MesmerizeImmunity,
		SpecialAbility::CharmImmunity,
		SpecialAbility::StunImmunity,
		SpecialAbility::SnareImmunity,
		SpecialAbility::FearImmunity,
		SpecialAbility::DispellImmunity,
		SpecialAbility::MeleeImmunity,
		SpecialAbility::MagicImmunity,
		SpecialAbility::FleeingImmunity,
		SpecialAbility::MeleeImmunityExceptBane,
		SpecialAbility::MeleeImmunityExceptMagical,
		SpecialAbility::AggroImmunity,
		SpecialAbility::BeingAggroImmunity,
		SpecialAbility::CastingFromRangeImmunity,
		SpecialAbility::FeignDeathImmunity,
		SpecialAbility::TauntImmunity,
		SpecialAbility::NoBuffHealFriends,
		SpecialAbility::PacifyImmunity,
		SpecialAbility::DestructibleObject,
		SpecialAbility::HarmFromClientImmunity,
		SpecialAbility::AlwaysFlee,
		SpecialAbility::AllowBeneficial,
		SpecialAbility::DisableMelee,
		SpecialAbility::AllowedToTank,
		SpecialAbility::IgnoreRootAggroRules,
		SpecialAbility::ProximityAggro,
		SpecialAbility::RangedAttackImmunity,
		SpecialAbility::ClientDamageImmunity,
		SpecialAbility::NPCDamageImmunity,
		SpecialAbility::ClientAggroImmunity,
		SpecialAbility::NPCAggroImmunity,
		SpecialAbility::MemoryFadeImmunity,
		SpecialAbility::OpenImmunity,
		SpecialAbility::AssassinateImmunity,
		SpecialAbility::HeadshotImmunity,
		SpecialAbility::BotAggroImmunity,
		SpecialAbility::BotDamageImmunity,
		SpecialAbility::BlindImmunity
	};

	// These abilities have parameters that need to be parsed out individually
	static const std::map<uint32, std::vector<std::string>> parameter_special_abilities = {
		{ SpecialAbility::Summon, { "Cooldown in Milliseconds", "Health Percentage" } },
		{
			SpecialAbility::Enrage,
			{
				"Health Percentage",
				"Duration in Milliseconds",
				"Cooldown in Milliseconds"
			}
		},
		{
			SpecialAbility::Rampage,
			{
				"Chance",
				"Targets",
				"Flat Damage Bonus",
				"Ignore Armor Percentage",
				"Ignore Flat Armor Amount",
				"Critical Chance",
				"Flat Critical Chance Bonus"
			}
		},
		{
			SpecialAbility::AreaRampage,
			{
				"Targets",
				"Normal Attack Damage Percentage",
				"Flat Damage Bonus",
				"Ignore Armor Percentage",
				"Ignore Flat Armor Amount",
				"Critical Chance",
				"Flat Critical Chance Bonus"
			}
		},
		{
			SpecialAbility::Flurry,
			{
				"Attacks",
				"Normal Attack Damage Percentage",
				"Flat Damage Bonus",
				"Ignore Armor Percentage",
				"Ignore Flat Armor Amount",
				"Critical Chance",
				"Flat Critical Chance Bonus"
			}
		},
		{
			SpecialAbility::RangedAttack,
			{
				"Attacks",
				"Maximum Range",
				"Chance",
				"Damage Percentage",
				"Minimum Range"
			}
		},
		{ SpecialAbility::TunnelVision, { "Aggro Modifier on Non-Tanks" } },
		{ SpecialAbility::Leash, { "Range" } },
		{ SpecialAbility::Tether, { "Range" } },
		{ SpecialAbility::FleePercent, { "Health Percentage", "Chance" } },
		{
			SpecialAbility::NPCChaseDistance,
			{
				"Maximum Distance",
				"Minimum Distance",
				"Ignore Line of Sight"
			}
		},
		{ SpecialAbility::CastingResistDifficulty, { "Resist Difficulty Value" } },
		{
			SpecialAbility::CounterAvoidDamage,
			{
				"Reduction Percentage for Block, Dodge, Parry, and Riposte",
				"Reduction Percentage for Riposte",
				"Reduction Percentage for Block",
				"Reduction Percentage for Parry",
				"Reduction Percentage for Dodge",
			}
		},
		{
			SpecialAbility::ModifyAvoidDamage,
			{
				"Addition Percentage for Block, Dodge, Parry, and Riposte",
				"Addition Percentage for Riposte",
				"Addition Percentage for Block",
				"Addition Percentage for Parry",
				"Addition Percentage for Dodge",
			}
		},
	};

	std::vector<std::string> messages = { };

	for (const auto& e : toggleable_special_abilities) {
		if (GetSpecialAbility(e)) {
			messages.emplace_back(
				fmt::format(
					"{} ({})",
					SpecialAbility::GetName(e),
					e
				)
			);
		}
	}

	int slot_id;

	for (const auto& e : parameter_special_abilities) {
		if (GetSpecialAbility(e.first)) {
			slot_id = 0;

			for (const auto& a : e.second) {
				messages.emplace_back(
					fmt::format(
						"{} ({}) | {}: {}",
						SpecialAbility::GetName(e.first),
						e.first,
						a,
						GetSpecialAbilityParam(e.first, slot_id)
					)
				);

				slot_id++;
			}
		}
	}

	if (messages.empty()) {
		c->Message(
			Chat::White,
			fmt::format(
				"{} has no special abilities.",
				c->GetTargetDescription(this)
			).c_str()
		);
		return;
	}

	c->Message(
		Chat::White,
		fmt::format(
			"{} has the following special abilit{}:",
			c->GetTargetDescription(this),
			messages.size() != 1 ? "ies" : "y"
		).c_str()
	);

	std::sort(
		messages.begin(),
		messages.end(),
		[](const std::string& a, const std::string& b) {
			return a < b;
		}
	);

	for (const auto& e : messages) {
		c->Message(Chat::White, e.c_str());
	}
}

void NPC::DoNpcToNpcAggroScan()
{
	for (auto &close_mob : GetCloseMobList(GetAggroRange())) {
		Mob *mob = close_mob.second;
		if (!mob) {
			continue;
		}

		if (!mob->IsNPC()) {
			continue;
		}

		if (CheckWillAggro(mob)) {
			AddToHateList(mob);
		}
	}

	AI_scan_area_timer->Disable();
	AI_scan_area_timer->Start(
		RandomTimer(RuleI(NPC, NPCToNPCAggroTimerMin), RuleI(NPC, NPCToNPCAggroTimerMax)),
		false
	);
}

int NPC::GetPetOriginClass() {
	if (!GetPetSpellID()) {
		return Class::None;
	}

	for (int i = Class::Warrior; i <= Class::Berserker; i++) {
		if (GetSpellLevel(GetPetSpellID(), i) < UINT8_MAX) {
			return i;
		}
	}

	return Class::None;
}

bool NPC::FacesTarget()
{
	const std::string& excluded_races_rule = RuleS(NPC, ExcludedFaceTargetRaces);

	if (excluded_races_rule.empty()) {
		return true;
	}

	const auto& v = Strings::Split(excluded_races_rule, ",");

	return std::find(v.begin(), v.end(), std::to_string(GetBaseRace())) == v.end();
}

bool NPC::CanPetTakeItem(const EQ::ItemInstance *inst)
{
	if (!inst) {
		return false;
	}

	if (!IsPetOwnerOfClientBot() && !IsCharmedPet()) {
		return false;
	}

	const bool can_take_nodrop = (RuleB(Pets, CanTakeNoDrop) || inst->GetItem()->NoDrop != 0)
								 || inst->GetItem()->NoRent == 0;

	const bool is_charmed_with_attuned = IsCharmed() && inst->IsAttuned();

	auto o = GetOwner() && GetOwner()->IsClient() ? GetOwner()->CastToClient() : nullptr;

	struct Check {
		bool condition;
		std::string message;
	};

	const Check checks[] = {
		{inst->IsAttuned(), "I cannot equip attuned items, master."},
		{!can_take_nodrop || is_charmed_with_attuned, "I cannot equip no-drop items, master."},
		{inst->GetItem()->IsQuestItem(), "I cannot equip quest items, master."},
		{!inst->GetItem()->IsPetUsable(), "I cannot equip that item, master."}
	};

	// Iterate over checks and return false if any condition is true
	for (const auto &c : checks) {
		if (c.condition) {
			if (o) {
				o->Message(Chat::PetResponse, fmt::format("{} says '{}'", GetCleanName(), c.message).c_str());
			}
			return false;
		}
	}

	return true;
}

bool NPC::IsGuildmasterForClient(Client *c) {
	std::map<uint8, uint8> guildmaster_map = {
		{ Class::Warrior, Class::WarriorGM },
		{ Class::Cleric, Class::ClericGM },
		{ Class::Paladin, Class::PaladinGM },
		{ Class::Ranger, Class::RangerGM },
		{ Class::ShadowKnight, Class::ShadowKnightGM },
		{ Class::Druid, Class::DruidGM },
		{ Class::Monk, Class::MonkGM },
		{ Class::Bard, Class::BardGM },
		{ Class::Rogue, Class::RogueGM },
		{ Class::Shaman, Class::ShamanGM },
		{ Class::Necromancer, Class::NecromancerGM },
		{ Class::Wizard, Class::WizardGM },
		{ Class::Magician, Class::MagicianGM },
		{ Class::Enchanter, Class::EnchanterGM },
		{ Class::Beastlord, Class::BeastlordGM },
		{ Class::Berserker, Class::BerserkerGM },
	};

	if (guildmaster_map.find(c->GetClass()) != guildmaster_map.end()) {
		if (guildmaster_map[c->GetClass()] == GetClass()) {
			return true;
		}
	}

	return false;
}

bool NPC::CheckHandin(
	Client *c,
	std::map<std::string, uint32> handin,
	std::map<std::string, uint32> required,
	std::vector<EQ::ItemInstance *> items
)
{
	auto h = Handin{};
	auto r = Handin{};

	std::string log_handin_prefix = fmt::format("[{}] -> [{}]", c->GetCleanName(), GetCleanName());

	// if the npc is a multi-quest npc, we want to re-use our previously set hand-in bucket
	if (!m_handin_started && IsMultiQuestEnabled()) {
		h = m_hand_in;
	}

	if (IsMultiQuestEnabled()) {
		LogNpcHandin("{} Multi-Quest hand-in enabled", log_handin_prefix);
	}

	std::vector<std::pair<const std::map<std::string, uint32>&, Handin&>> datasets = {};

	// if we've already started the hand-in process, we don't want to re-process the hand-in data
	// we continue to use the originally set hand-in bucket and decrement from it with each successive hand-in
	if (m_handin_started) {
		h = m_hand_in;
	} else {
		datasets.emplace_back(handin, h);
	}
	datasets.emplace_back(required, r);

	const std::string set_hand_in  = "Hand-in";
	const std::string set_required = "Required";
	for (const auto &[data_map, current_handin]: datasets) {
		std::string current_dataset = &current_handin == &h ? set_hand_in : set_required;
		for (const auto &[key, value]: data_map) {
			LogNpcHandinDetail("Processing [{}] key [{}] value [{}]", current_dataset, key, value);

			// Handle items
			if (Strings::IsNumber(key)) {
				if (const auto *exists = database.GetItem(Strings::ToUnsignedInt(key));
					exists && current_dataset == set_required) {
					current_handin.items.emplace_back(HandinEntry{.item_id = key, .count = value});
				}
				continue;
			}

			// Handle money and any other key-value pairs
			if (key == "platinum") { current_handin.money.platinum = value; }
			else if (key == "gold") { current_handin.money.gold = value; }
			else if (key == "silver") { current_handin.money.silver = value; }
			else if (key == "copper") { current_handin.money.copper = value; }
		}
	}

	// pull hand-in items from the item instances
	if (!m_handin_started) {
		for (const auto &i: items) {
			if (!i) {
				continue;
			}

			// Stamp the owner. On a multi-quest NPC this bucket is carried across trades (ResetHandin
			// deliberately does not clear it), so entries handed in by DIFFERENT players accumulate
			// side by side. Recording who each one came from is what lets the NPC give them back to
			// the right person if it is killed before the quest is completed.
			const uint32 original_count = std::max(
				static_cast<uint16>(i->IsStackable() ? i->GetCharges() : 1),
				static_cast<uint16>(1)
			);
			// Clone does not retain the original trade instance's native delivery tag.
			const uint32 task_delivered_count = std::min(
				original_count, static_cast<uint32>(std::max(i->GetTaskDeliveredCount(), 0))
			);
			h.items.emplace_back(
				HandinEntry{
					.item_id = std::to_string(i->GetItem()->ID),
					.count = original_count,
					.item = i->Clone(),
					.is_multiquest_item = false,
					.handed_in_by = c ? c->CharacterID() : 0,
					.original_count = original_count,
					.task_delivered_count = task_delivered_count
				}
			);
		}
	}

	// compare hand-in to required, the item_id can be in any slot
	bool requirement_met = true;

	// money
	bool money_met = h.money.platinum == r.money.platinum
					 && h.money.gold == r.money.gold
					 && h.money.silver == r.money.silver
					 && h.money.copper == r.money.copper;

	// items
	bool normalize = true;
	for (auto required_item : required) {
		LogDebug("Checking required item first [{}] second[{}]", required_item.first, required_item.second);
		int item_id = Strings::ToInt(required_item.first);
		if (item_id > 1000000) {
			normalize = false;
			break;
		}
	}

	// if we started the hand-in process, we want to use the hand-in items from the member variable hand-in bucket
	auto &handin_items = !m_handin_started ? h.items : m_hand_in.items;

	for (auto &h_item: h.items) {
		LogNpcHandinDetail(
			"{} Hand-in item [{}] ({}) count [{}] is_multiquest_item [{}]",
			log_handin_prefix,
			h_item.item->GetItem()->Name,
			h_item.item_id,
			h_item.count,
			h_item.is_multiquest_item
		);
	}

	// remove items from the hand-in bucket that were used to fulfill the requirement
	std::vector<HandinEntry> items_to_remove;

	// Multi-quest: mark which handed-in items are a contribution to the quest, so they are BANKED on
	// the NPC rather than handed straight back by ReturnHandinItems (which returns everything not
	// flagged here). Anything unflagged goes back to the player, so this predicate decides whether a
	// multi-quest can accumulate an item at all.
	//
	// It MUST use the same matching rules as the fulfilment check below, or an item can satisfy the
	// requirement while never being recognised as a contribution. It previously compared the raw id
	// string and demanded an exact count match, which broke two things silently:
	//
	//   - Tiered items. An Enchanted/Legendary drop is base_id + 1,000,000 / + 2,000,000. The
	//     fulfilment check normalises (id % 1000000), so a tiered item COMPLETES a quest - but the raw
	//     string compare never matched, so it could never be BANKED toward one. The player watched it
	//     bounce back to their cursor and assumed the NPC did not want it.
	//   - Partial stacks. "10 Bone Chips" with a player contributing 4 is the entire point of a
	//     multi-quest, and 4 != 10 meant it never stuck.
	//
	// Any quantity of a required item is a legitimate partial contribution, so id match alone is the
	// condition - count is the fulfilment check's business, not ours. Items that match NO requirement
	// stay unflagged and are still returned to the player, which is what keeps a mis-handed item safe.
	//
	// Iterate handin_items, not m_hand_in.items: on the first CheckHandin call m_hand_in has not been
	// populated yet (that happens further down), so flagging it there was a no-op on the first pass.
	// handin_items aliases h.items on the first call and m_hand_in.items thereafter, and h is copied
	// into m_hand_in below, so the flags survive either way.
	//
	// This runs BEFORE before_handin_state is snapshotted, so the flags are captured in that snapshot
	// and survive the restore that happens when the requirement is not yet met - which is exactly the
	// path a partial multi-quest contribution takes.
	if (IsMultiQuestEnabled()) {
		for (auto &h_item: handin_items) {
			for (const auto &r_item: r.items) {
				const bool id_match =
					(!normalize && h_item.item_id == r_item.item_id) ||
					(normalize && (Strings::ToInt(h_item.item_id) % 1000000) == Strings::ToInt(r_item.item_id));

				if (id_match) {
					h_item.is_multiquest_item = true;
					break;
				}
			}
		}
	}

	// check if the hand-in items fulfill the requirement
	bool items_met = true;
	if (!handin_items.empty() && !r.items.empty()) {
		std::vector<HandinEntry> before_handin_state = handin_items;
		for (const auto &r_item : r.items) {
			uint32 remaining_requirement = r_item.count;
			bool fulfilled = false;

			// Process the hand-in items using a standard for loop
			for (size_t i = 0; i < handin_items.size() && remaining_requirement > 0; ++i) {
				auto &h_item = handin_items[i];

				// Check if the item IDs match (normalize if necessary)
				bool id_match = (!normalize && h_item.item_id == r_item.item_id) ||
								(normalize && (Strings::ToInt(h_item.item_id) % 1000000) == Strings::ToInt(r_item.item_id));

				if (id_match) {
					uint32 used_count = std::min(remaining_requirement, h_item.count);
					// If the item is a multi-quest item, we don't want to consume it for the hand-in bucket
					if (!IsMultiQuestEnabled()) {
						h_item.count -= used_count;
					}
					remaining_requirement -= used_count;

					LogNpcHandinDetail(
						"{} >>>> Using item [{}] ({}) count [{}] to fulfill [{}], remaining requirement [{}]",
						log_handin_prefix,
						h_item.item->GetItem()->Name,
						h_item.item_id,
						used_count,
						r_item.item_id,
						remaining_requirement
					);

					// If the item is fully consumed, mark it for removal
					if (h_item.count == 0) {
						items_to_remove.push_back(h_item);
					}
				}
			}

			// If we cannot fulfill the requirement, mark as not met
			if (remaining_requirement > 0) {
				LogNpcHandinDetail(
					"{} >>>> Failed to fulfill requirement for [{}], remaining [{}]",
					log_handin_prefix,
					r_item.item_id,
					remaining_requirement
				);
				items_met = false;
				break;
			} else {
				fulfilled = true;
			}
		}

		// reset the hand-in items to the state prior to processing the hand-in
		// if we failed to fulfill the requirement
		//
		// Russianranger fork F38: the money has to match too. Restoring only
		// on an item mismatch left matched stacks decremented when the coin was
		// wrong, so the failed trade handed back a short stack (3 skins offered with
		// 20 gold instead of 21 came back as 2). Multi-quest items are never
		// decremented and their contribution flags are part of the snapshot.
		if (!items_met || !money_met) {
			handin_items = before_handin_state;
			items_to_remove.clear();
		}
	}
	else if (h.items.empty() && r.items.empty()) { // no items required, money only
		items_met = true;
	}
	else {
		items_met = false;
	}

	requirement_met = money_met && items_met;

	// in-case we trigger CheckHand-in multiple times, only set these once
	if (!m_handin_started) {
		m_handin_started  = true;
		m_hand_in         = h;

		if (IsMultiQuestEnabled()) {
			// original_items is the OWNERSHIP list: every ItemInstance clone this NPC has made is freed
			// through it (ResetMultiQuest / ResetHandin / ~NPC all free via original_items, and items
			// shares the same pointers - it is a shallow copy).
			//
			// So it must never forget a clone. Overwriting it with `items` would do exactly that on a
			// multi-quest NPC: ReturnHandinItems erases the items it hands back from `items` but leaves
			// them in original_items, and this runs again on the NEXT hand-in - so a straight
			// assignment drops those pointers on the floor and nothing ever frees them. One leaked
			// clone per item a player hands a multi-quest NPC that the quest does not want.
			//
			// Append only what is new instead, so original_items keeps owning everything it ever made.
			// (h carries the previous bucket forward - see `h = m_hand_in` at the top of this function -
			// so m_hand_in.original_items still holds the earlier trades' entries at this point.)
			for (const auto &i : m_hand_in.items) {
				const bool already_owned = std::any_of(
					m_hand_in.original_items.begin(),
					m_hand_in.original_items.end(),
					[&](const HandinEntry &o) { return o.item == i.item; }
				);

				if (!already_owned) {
					m_hand_in.original_items.push_back(i);
				}
			}
		}
		else {
			// Non-multi-quest: ResetHandin() frees original_items and wipes the bucket after every
			// trade, so there is nothing to carry forward and a straight snapshot is correct.
			m_hand_in.original_items = m_hand_in.items;
		}

		m_hand_in.original_money = m_hand_in.money;
	}

	// check if npc is guildmaster
	if (IsGuildmaster()) {
		for (const auto &remove_item : items_to_remove) {
			if (!remove_item.item) {
				continue;
			}

			if (!IsDisciplineTome(remove_item.item->GetItem())) {
				continue;
			}

			if (IsGuildmasterForClient(c)) {
				c->TrainDiscipline(remove_item.item->GetID());
				m_hand_in.items.erase(
					std::remove_if(
						m_hand_in.items.begin(),
						m_hand_in.items.end(),
						[&](const HandinEntry &i) {
							bool removed = i.item == remove_item.item;
							if (removed) {
								LogNpcHandin(
									"{} Hand-in success, removing discipline tome [{}] from hand-in bucket",
									log_handin_prefix,
									i.item_id
								);
							}
							return removed;
						}
					),
					m_hand_in.items.end()
				);
			} else {
				Say("You are not a member of my guild. I will not train you!");
				requirement_met = false;
				break;
			}
		}
	}

	// print current hand-in bucket
	LogNpcHandin(
		"{} > Before processing hand-in | requirement_met [{}] item_count [{}] platinum [{}] gold [{}] silver [{}] copper [{}]",
		log_handin_prefix,
		requirement_met,
		h.items.size(),
		h.money.platinum,
		h.money.gold,
		h.money.silver,
		h.money.copper
	);

	LogNpcHandin(
		"{} >> Handed Items | Item(s) ({}) platinum [{}] gold [{}] silver [{}] copper [{}]",
		log_handin_prefix,
		h.items.size(),
		h.money.platinum,
		h.money.gold,
		h.money.silver,
		h.money.copper
	);

	int item_count = 1;
	for (const auto &i: h.items) {
		LogNpcHandin(
			"{} >>> item{} [{}] ({}) count [{}]",
			log_handin_prefix,
			item_count,
			i.item->GetItem()->Name,
			i.item_id,
			i.count
		);
		item_count++;
	}

	LogNpcHandin(
		"{} >> Required Items | Item(s) ({}) platinum [{}] gold [{}] silver [{}] copper [{}]",
		log_handin_prefix,
		r.items.size(),
		r.money.platinum,
		r.money.gold,
		r.money.silver,
		r.money.copper
	);

	item_count = 1;
	for (const auto &i: r.items) {
		auto item = database.GetItem(Strings::ToUnsignedInt(i.item_id));

		LogNpcHandin(
			"{} >>> item{} [{}] ({}) count [{}]",
			log_handin_prefix,
			item_count,
			item ? item->Name : "Unknown",
			i.item_id,
			i.count
		);

		item_count++;
	}

	if (requirement_met) {
		std::vector<std::string> log_entries = {};
		for (const auto &remove_item: items_to_remove) {
			m_hand_in.items.erase(
				std::remove_if(
					m_hand_in.items.begin(),
					m_hand_in.items.end(),
					[&](const HandinEntry &i) {
						bool removed = (remove_item.item == i.item);
						if (removed) {
							log_entries.emplace_back(
								fmt::format(
									"{} >>> Hand-in success | Removing from hand-in bucket | item [{}] ({}) count [{}]",
									log_handin_prefix,
									i.item->GetItem()->Name,
									i.item_id,
									i.count
								)
							);
						}
						return removed;
					}
				),
				m_hand_in.items.end()
			);
		}

		// log successful hand-in items
		if (!log_entries.empty()) {
			for (const auto& log : log_entries) {
				LogNpcHandin("{}", log);
			}
		}

		// decrement successful hand-in money from current hand-in bucket
		if (h.money.platinum > 0 || h.money.gold > 0 || h.money.silver > 0 || h.money.copper > 0) {
			LogNpcHandin(
				"{} Hand-in success, removing money p [{}] g [{}] s [{}] c [{}]",
				log_handin_prefix,
				h.money.platinum,
				h.money.gold,
				h.money.silver,
				h.money.copper
			);
			m_hand_in.money.platinum -= h.money.platinum;
			m_hand_in.money.gold -= h.money.gold;
			m_hand_in.money.silver -= h.money.silver;
			m_hand_in.money.copper -= h.money.copper;
		}

		LogNpcHandin(
			"{} > End of hand-in | requirement_met [{}] item_count [{}] platinum [{}] gold [{}] silver [{}] copper [{}]",
			log_handin_prefix,
			requirement_met,
			m_hand_in.items.size(),
			m_hand_in.money.platinum,
			m_hand_in.money.gold,
			m_hand_in.money.silver,
			m_hand_in.money.copper
		);
		for (const auto &i: m_hand_in.items) {
			LogNpcHandin(
				"{} Hand-in success, item [{}] ({}) count [{}]",
				log_handin_prefix,
				i.item->GetItem()->Name,
				i.item_id,
				i.count
			);
		}
	}

	// when we meet requirements under multi-quest, we want to reset the hand-in bucket
	if (requirement_met && IsMultiQuestEnabled()) {
		ResetMultiQuest();
	}

	return requirement_met;
}

void NPC::ReconcileHandinTaskDeliveries()
{
	m_hand_in.items.erase(
		std::remove_if(
			m_hand_in.items.begin(),
			m_hand_in.items.end(),
			[](HandinEntry &i) {
				// Native delivery and accepted script claims can consume the same units.
				// Cap against the original quantity instead of subtracting twice from the remainder.
				// Entries without captured native consumption keep their script remainder.
				if (i.original_count > 0 && i.task_delivered_count > 0) {
					const uint32 delivered = std::min(i.task_delivered_count, i.original_count);
					i.count = std::min(i.count, i.original_count - delivered);
				}
				// original_items owns the clone until reset or NPC destruction.
				return i.count == 0;
			}
		),
		m_hand_in.items.end()
	);
}

NPC::Handin NPC::ReturnHandinItems(Client *c)
{
	ReconcileHandinTaskDeliveries();

	// player event
	std::vector<PlayerEvent::HandinEntry> handin_items;
	PlayerEvent::HandinMoney              handin_money{};
	std::vector<PlayerEvent::HandinEntry> return_items;
	PlayerEvent::HandinMoney              return_money{};
	for (const auto& i : m_hand_in.original_items) {
		if (i.item && i.item->GetItem()) {
			handin_items.emplace_back(
				PlayerEvent::HandinEntry{
					.item_id = i.item->GetID(),
					.item_name = i.item->GetItem()->Name,
					.augment_ids = i.item->GetAugmentIDs(),
					.augment_names = i.item->GetAugmentNames(),
					.charges = i.item->IsStackable() ? static_cast<uint16>(i.original_count ? i.original_count : i.count) : std::max(static_cast<uint16>(i.item->GetCharges()), static_cast<uint16>(1))
				}
			);
		}
	}

	auto returned = m_hand_in;

	// check if any money was handed in
	if (m_hand_in.original_money.platinum > 0 ||
		m_hand_in.original_money.gold > 0 ||
		m_hand_in.original_money.silver > 0 ||
		m_hand_in.original_money.copper > 0
		) {
		handin_money.copper   = m_hand_in.original_money.copper;
		handin_money.silver   = m_hand_in.original_money.silver;
		handin_money.gold     = m_hand_in.original_money.gold;
		handin_money.platinum = m_hand_in.original_money.platinum;
	}

	// if scripts have their own implementation of returning items instead of
	// going through return_items, this guards against returning items twice (duplicate items)
	bool external_returned_items = c->GetExternalHandinItemsReturned().size() > 0;
	bool returned_items_already = false;
	for (auto &handin_item: m_hand_in.items) {
		for (auto &i: c->GetExternalHandinItemsReturned()) {
			auto item = database.GetItem(i);
			if (item && std::to_string(item->ID) == handin_item.item_id) {
				LogNpcHandin(" -- External quest methods already returned item [{}] ({})", item->Name, item->ID);
				returned_items_already = true;
			}
		}
	}

	if (returned_items_already) {
		LogNpcHandin("External quest methods returned items, not returning items to player via ReturnHandinItems");
	}

	bool returned_handin = false;
	m_hand_in.items.erase(
		std::remove_if(
			m_hand_in.items.begin(),
			m_hand_in.items.end(),
			[&](HandinEntry &i) {
				if (i.count > 0 && i.item && i.item->GetItem() && !i.is_multiquest_item && !returned_items_already) {
					// The event and returned stack must describe the same positive remainder.
					if (i.item->IsStackable()) {
						i.item->SetCharges(i.count);
					}

					return_items.emplace_back(
						PlayerEvent::HandinEntry{
							.item_id = i.item->GetID(),
							.item_name = i.item->GetItem()->Name,
							.augment_ids = i.item->GetAugmentIDs(),
							.augment_names = i.item->GetAugmentNames(),
							.charges = i.item->IsStackable() ? static_cast<uint16>(i.count) : std::max(static_cast<uint16>(i.item->GetCharges()), static_cast<uint16>(1))
						}
					);

					c->PushItemOnCursor(*i.item, true);
					LogNpcHandin(
						"Hand-in remainder, returning item [{}] count [{}] i.is_multiquest_item [{}]",
						i.item->GetItem()->Name,
						i.count,
						i.is_multiquest_item
					);

					returned_handin = true;
					return true; // Mark this item for removal
				}
				return false;
			}
		),
		m_hand_in.items.end()
	);

	// check if any money was handed in via external quest methods
	auto em = c->GetExternalHandinMoneyReturned();

	bool money_returned_via_external_quest_methods =
			 em.copper > 0 ||
			 em.silver > 0 ||
			 em.gold > 0 ||
			 em.platinum > 0;

	// check if any money was handed in
	bool money_handed = m_hand_in.money.platinum > 0 ||
						m_hand_in.money.gold > 0 ||
						m_hand_in.money.silver > 0 ||
						m_hand_in.money.copper > 0;
	if (money_handed && !money_returned_via_external_quest_methods) {
		c->AddMoneyToPP(
			m_hand_in.money.copper,
			m_hand_in.money.silver,
			m_hand_in.money.gold,
			m_hand_in.money.platinum,
			true
		);
		returned_handin = true;
		LogNpcHandin(
			"Hand-in failed, returning money p [{}] g [{}] s [{}] c [{}]",
			m_hand_in.money.platinum,
			m_hand_in.money.gold,
			m_hand_in.money.silver,
			m_hand_in.money.copper
		);

		// player event
		return_money.copper   = m_hand_in.money.copper;
		return_money.silver   = m_hand_in.money.silver;
		return_money.gold     = m_hand_in.money.gold;
		return_money.platinum = m_hand_in.money.platinum;

		// if multi-quest and we returned money, reset the hand-in bucket
		if (IsMultiQuestEnabled()) {
			m_hand_in.money = {};
			m_hand_in.original_money = {};
		}
	}

	if (money_returned_via_external_quest_methods) {
		LogNpcHandin(
			"Money handed in was returned via external quest methods, not returning money to player via ReturnHandinItems | handed-in p [{}] g [{}] s [{}] c [{}] returned-external p [{}] g [{}] s [{}] c [{}] source [{}]",
			m_hand_in.money.platinum,
			m_hand_in.money.gold,
			m_hand_in.money.silver,
			m_hand_in.money.copper,
			em.platinum,
			em.gold,
			em.silver,
			em.copper,
			em.return_source
		);
	}

	m_has_processed_handin_return = returned_handin;

	if (returned_handin) {
		Say(
			fmt::format(
				"I have no need for this {}, you can have it back.",
				c->GetCleanName()
			).c_str()
		);
	}

	const bool handed_in_money = (
		handin_money.platinum > 0 ||
		handin_money.gold > 0 ||
		handin_money.silver > 0 ||
		handin_money.copper > 0
	);
	const bool event_has_data_to_record = !handin_items.empty() || handed_in_money;

	if (PlayerEventLogs::Instance()->IsEventEnabled(PlayerEvent::NPC_HANDIN) && event_has_data_to_record) {
		auto e = PlayerEvent::HandinEvent{
			.npc_id = GetNPCTypeID(),
			.npc_name = GetCleanName(),
			.handin_items = handin_items,
			.handin_money = handin_money,
			.return_items = return_items,
			.return_money = return_money,
			.is_quest_handin = parse->HasQuestSub(GetNPCTypeID(), EVENT_TRADE)
		};

		RecordPlayerEventLogWithClient(c, PlayerEvent::NPC_HANDIN, e);
	}

	return returned;
}

void NPC::ResetHandin()
{
	// Reconcile even when returns were disabled, before a multiquest bucket is retained.
	ReconcileHandinTaskDeliveries();

	LogNpcHandin("Resetting hand-in bucket for [{}]", GetCleanName());
	m_has_processed_handin_return = false;
	m_handin_started              = false;
	if (!IsMultiQuestEnabled()) {
		for (auto &i: m_hand_in.original_items) {
			safe_delete(i.item);
		}

		m_hand_in = {};
	} else {
		m_hand_in.original_items.erase(
			std::remove_if(
				m_hand_in.original_items.begin(),
				m_hand_in.original_items.end(),
				[this](HandinEntry &original) {
					const bool retained = std::any_of(
						m_hand_in.items.begin(), m_hand_in.items.end(),
						[&original](const HandinEntry &active) { return active.item == original.item; }
					);
					if (retained) {
						return false;
					}
					// Return logging is complete; no active entry aliases this clone.
					safe_delete(original.item);
					return true;
				}
			),
			m_hand_in.original_items.end()
		);
	}
}

// The next free parcel slot for a character, without needing a Client object.
//
// Client::FindNextFreeParcelSlot does the same thing, but it is a member function and an NPC can die
// with no client anywhere near it - and the owner we are returning an item to is, by definition,
// often not online. Same query, same rules.
static int32 NMSFindFreeParcelSlot(uint32 char_id)
{
	const auto parcels = CharacterParcelsRepository::GetWhere(
		database,
		fmt::format("char_id = '{}' ORDER BY slot_id ASC", char_id)
	);

	if (parcels.empty()) {
		return PARCEL_BEGIN_SLOT;
	}

	for (uint32 i = PARCEL_BEGIN_SLOT; i <= (uint32) RuleI(Parcel, ParcelMaxItems); i++) {
		const auto it = std::find_if(
			parcels.cbegin(), parcels.cend(),
			[&](const auto &p) { return p.slot_id == i; }
		);
		if (it == parcels.cend()) {
			return i;
		}
	}

	return INVALID_INDEX;
}

// The NPC died still holding multi-quest hand-in items that nobody had completed the quest with.
// Give each one back to the player who handed it in.
//
// This used to put them on the CORPSE (AddLootDrop with a NewNpcEntity lootdrop entry). That is the
// wrong destination: these are not loot. They are one specific player's property, temporarily in the
// NPC's hands, and handing them to whoever happened to land the killing blow is no more correct than
// handing them to everybody. It also dropped any NoDrop item entirely, destroying it.
//
// So they never touch the loot system at all now. They go straight back to their owner, the same way
// a quest turn-in reward does.
void NPC::ReturnMultiQuestItemsOnDeath()
{
	if (!IsMultiQuestEnabled()) {
		return;
	}

	for (auto &i : m_hand_in.items) {
		if (!i.is_multiquest_item || !i.item) {
			continue;
		}

		if (i.handed_in_by == 0) {
			// Cannot happen: every entry is stamped in CheckHandin. Log loudly rather than quietly
			// destroy somebody's item if it somehow does.
			LogError(
				"NPC [{}] holds multi-quest item [{}] with no recorded owner - cannot return it",
				GetCleanName(), i.item_id
			);
			continue;
		}

		// Owner is standing here: straight to their cursor, exactly like a turn-in reward. Pushing the
		// ItemInstance itself (rather than re-creating it from an id) keeps its charges, augments,
		// attunement, bag contents and custom data intact.
		//
		// The return value is NOT "did the push work". PushItemOnCursor always puts the item on the
		// cursor and always tells the client about it; what it returns is whether the follow-up
		// database.SaveCursor() persisted. So a false here means the player HAS the item - treating it
		// as a failure and parcelling it as well would hand them two copies of it.
		if (Client *owner = entity_list.GetClientByCharID(i.handed_in_by)) {
			if (!owner->PushItemOnCursor(*i.item, true)) {
				LogError(
					"NPC [{}] returned multi-quest item [{}] to [{}] but failed to persist their cursor",
					GetCleanName(), i.item_id, owner->GetCleanName()
				);
			}
			owner->Message(
				Chat::Yellow,
				"%s died before the task was finished. Your %s has been returned to you.",
				GetCleanName(), i.item->GetItem()->Name
			);
			LogNpcHandin(
				"[{}] returned multi-quest item [{}] to [{}] on death",
				GetCleanName(), i.item_id, owner->GetCleanName()
			);
			continue;
		}

		// Owner is not here. Parcel it - the item is theirs, and there is nowhere in this zone it
		// could sit that would ever reach them.
		//
		// This mirrors Client::DoParcelSend (parcels.cpp) exactly, and it has to: parcel retrieval
		// rebuilds the item from ONLY what is written here, via CreateItem(item_id, quantity, aug1..6)
		// plus the containers table. Anything not stored is destroyed on retrieval - so the augments,
		// the real charge count and any bag contents all have to be written out explicitly.
		const int32 slot = NMSFindFreeParcelSlot(i.handed_in_by);
		if (slot == INVALID_INDEX) {
			LogError(
				"NPC [{}] could not return multi-quest item [{}] to char [{}] - their parcel box is "
				"full. The item is LOST.",
				GetCleanName(), i.item_id, i.handed_in_by
			);
			continue;
		}

		CharacterParcelsRepository::CharacterParcels p{};
		p.id        = 0;
		p.char_id   = i.handed_in_by;
		p.from_name = GetCleanName();
		p.note      = "Returned - I was slain before your task was complete.";
		p.slot_id   = slot;
		p.sent_date = time(nullptr);
		p.item_id   = i.item->GetID();
		// Charges, not "1": a non-stackable with charges (a clicky, a limited-use item) carries them
		// here, and writing 1 would quietly strip the rest away.
		p.quantity  = i.item->IsStackable()
			? std::max(i.item->GetCharges(), static_cast<int16>(1))
			: (i.item->GetCharges() >= 0 ? i.item->GetCharges() : 1);

		if (i.item->IsAugmented()) {
			const auto augs = i.item->GetAugmentIDs();
			p.aug_slot_1 = augs.at(0);
			p.aug_slot_2 = augs.at(1);
			p.aug_slot_3 = augs.at(2);
			p.aug_slot_4 = augs.at(3);
			p.aug_slot_5 = augs.at(4);
			p.aug_slot_6 = augs.at(5);
		}

		const auto inserted = CharacterParcelsRepository::InsertOne(database, p);
		if (inserted.id == 0) {
			LogError(
				"NPC [{}] FAILED to parcel multi-quest item [{}] back to char [{}] - the item is LOST",
				GetCleanName(), i.item_id, i.handed_in_by
			);
			continue;
		}

		// A handed-in bag keeps what is inside it. These rows are the only record of the contents;
		// without them the owner gets an empty bag back.
		if (i.item->IsNoneEmptyContainer()) {
			std::vector<CharacterParcelsContainersRepository::CharacterParcelsContainers> contents;
			for (const auto &kv : *i.item->GetContents()) {
				if (!kv.second) {
					continue;
				}
				CharacterParcelsContainersRepository::CharacterParcelsContainers cpc{};
				cpc.parcels_id = inserted.id;
				cpc.slot_id    = kv.first;
				cpc.item_id    = kv.second->GetID();
				cpc.quantity   = kv.second->GetCharges() >= 0 ? kv.second->GetCharges() : 1;
				if (kv.second->IsAugmented()) {
					const auto augs = kv.second->GetAugmentIDs();
					cpc.aug_slot_1 = augs.at(0);
					cpc.aug_slot_2 = augs.at(1);
					cpc.aug_slot_3 = augs.at(2);
					cpc.aug_slot_4 = augs.at(3);
					cpc.aug_slot_5 = augs.at(4);
					cpc.aug_slot_6 = augs.at(5);
				}
				contents.push_back(cpc);
			}
			if (!contents.empty()) {
				CharacterParcelsContainersRepository::InsertMany(database, contents);
			}
		}

		// Tell them it arrived. Writing the row is not enough on its own: the parcel window is populated
		// from a cached list the client is sent, so an owner who is online in ANOTHER zone would sit
		// there with no notification and an unchanged parcel box until they next zoned.
		//
		// This is the same notification Client::DoParcelSend fires (parcels.cpp:531). World broadcasts
		// ServerOP_ParcelDelivery to every booted zone; whichever one holds a client of this name shows
		// the "parcel has arrived" message and refreshes their parcel status. If they are offline it
		// simply matches nobody, which is correct - the row is already safely in the table and they will
		// see it on their next login. We cannot use Client::SendParcelDeliveryToWorld here because there
		// is, by definition, no Client object for an absent owner - but it only wraps this packet.
		const std::string owner_name = database.GetCharNameByID(i.handed_in_by);
		if (!owner_name.empty()) {
			auto out = std::make_unique<ServerPacket>(ServerOP_ParcelDelivery, sizeof(Parcel_Struct));
			auto pd  = (Parcel_Struct *) out->pBuffer;
			pd->item_slot = inserted.slot_id;
			strn0cpy(pd->send_to, owner_name.c_str(), sizeof(pd->send_to));
			worldserver.SendPacket(out.get());
		}
		else {
			LogError(
				"NPC [{}] parcelled multi-quest item [{}] to char [{}] but could not resolve their name "
				"to notify them - the item is safe, they will see it on next login",
				GetCleanName(), i.item_id, i.handed_in_by
			);
		}

		LogNpcHandin(
			"[{}] parcelled multi-quest item [{}] back to absent char [{}] on death",
			GetCleanName(), i.item_id, i.handed_in_by
		);
	}

	// Every item has now been handed back (cursor or parcel), so the bucket's ItemInstance clones are
	// nobody's property any more. Nothing else frees them on this path: ResetHandin deliberately skips
	// multi-quest NPCs, ResetMultiQuest only runs when a quest is COMPLETED, and ~NPC() does not touch
	// m_hand_in - so without this, every item ever handed to a multi-quest NPC leaks when it dies.
	//
	// ResetMultiQuest is the right tool: items and original_items share the same ItemInstance pointers
	// (original_items is a shallow vector copy), and it frees via original_items and clears both. Safe
	// to call here because Death() runs once and the NPC is torn down straight after - there is no
	// later path that could touch a freed pointer, and no double-free.
	ResetMultiQuest();
}

void NPC::ResetMultiQuest() {
	LogNpcHandin("Resetting multi-quest hand-in bucket for [{}]", GetCleanName());
	for (auto &i: m_hand_in.original_items) {
		safe_delete(i.item);
	}

	m_hand_in = {};
}

void NPC::SetNPCTintIndex(uint32 index)
{
	auto outapp = new EQApplicationPacket(OP_SpawnAppearance, sizeof(SpawnAppearance_Struct));
	auto* s = (SpawnAppearance_Struct*) outapp->pBuffer;

	s->spawn_id  = GetID();
	s->type      = AppearanceType::NPCTintIndex;
	s->parameter = index;

	entity_list.QueueClients(this, outapp);
	safe_delete(outapp);
}
