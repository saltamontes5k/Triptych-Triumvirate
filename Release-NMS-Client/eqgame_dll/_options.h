#include "core_models.h"
#ifndef OPTIONS_H
#define OPTIONS_H

// isGammaRestoreOnCrashEnabled. When eqgame crashes, this restores your gamma. future EQ clients have this enabled.
// This also may fix eq trying to modify your gamma settings
bool isGammaRestoreOnCrashEnabled = true;

// isEQGOverrideEnabled if set to true will look for two new options files, eqg.ini and dirs.ini in eq path. This allows eqg route overriding, used by rof2plus
bool isEQGOverrideEnabled = true;

// isCpuSpeedFixEnabled was removed because of side effects. Instead check out https://github.com/xackery/eq-core-dll/releases/tag/v0.0.1 and distribute EQGraphicsDX9.dll

// isMQInjectsEnabled if set to true will cause some edge-inspired features to work:
// MQ2Spawns, MQ2Maps, MQ2Commands, MQ2Pulse, MQ2Spawns, MapPlugin, MQ2ItemDisplay, MQ2Labels
// NOT RECOMMENDED. Known to cause memory leaks due to mq2maps strings
bool isMQInjectsEnabled = true;

// isFovEnabled if set to true will enable the /fov and /camera commands for custom max zoom distance
bool isFovEnabled = true;

// isHeroTabEnabled if set to true drives the Class page of the inventory window (multiclass
// add/remove) from the dinput8.dll. Requires the EQS EQUI_Inventory.xml (Hero_ClassList,
// Hero_Info, Hero_AddButton, Hero_RemoveButton). The server side is OP_HeroRequest 0x1401.
bool isHeroTabEnabled = true;

// isMapWindowDisabled if set to true will do a soft patch to disable the map in game. If disabled, I suggest isMQInjectsEnabled being false as well, else npc data is still populated
bool isMapWindowDisabled = false;

// areLuclinModelsDisabled if set to true disables the ability for luclin models to load, forcing classic models
bool areLuclinModelsDisabled = false;

// isBazaarWindowDisabled if set to true will disable the bazaar window in game by doing a soft patch.
bool isBazaarWindowDisabled = false;

// isHeroicDisabled if set to true will make heroic stats not display
bool isHeroicDisabled = false;

// isMaxHPFixEnabled if set to true allows hp beyond 10 million, this is a rare situation for custom servers
// It also applies fixes where hp/mana/endurance state is more believed from server than client, this can cause strange status bar reports if client is out of sync
bool isMaxHPFixEnabled = false;

// isPatchmeDisabled if set to true will let you double click eqgame.exe and not get the "Please run EverQuest" message, will start properly
bool isPatchmeDisabled = true;

// isAchievementRowPoolFixEnabled if set to true raises the RoF2 achievement
// window's pool of row windows (sub_402F50, 0x402F50). Stock RoF2 sizes that
// pool from a per-category counter and silently drops every list entry past
// it, so categories with more than a few achievements render as a short,
// unscrollable stub. Required for this server's achievement catalog.
bool isAchievementRowPoolFixEnabled = true;

// isSaylinkFixEnabled if set to true, expands the item/say-link parser from 5 to 8 digit IDs so this
// server's Bazaar/trader/quest saylinks render as clickable links instead of [00000...] garbage.
// Required for this server (stock RoF2 only parses 5-digit link IDs); leave true.
bool isSaylinkFixEnabled = true;

// isEvolvingLinkMaskEnabled zeroes the evolve-group value the client puts in the link body
// (item object +0xEC). %04X pads and never truncates, so an item id above 0xFFFF spills the
// body past 77 characters and the reader then shows the hash tail in front of the name
// ("53Blood Spotted Robe (Legendary)"). ON: the body is well formed in this build, which is
// also the state in which the client hard-crashes, so this build reproduces the crash by
// design. The field-by-field body zeroing below makes this cave redundant.
bool isEvolvingLinkMaskEnabled = true;

// isCrashLoggerEnabled installs a first-chance vectored handler that writes the faulting
// context (plus a stack window) to nms_veh.txt next to eqgame.exe. ON: it also sees the
// exceptions IsBadReadPtr raises on purpose, so kernel32/ntdll faults are filtered out, and
// the file handle is opened at load because CreateFile inside the handler can deadlock.
bool isCrashLoggerEnabled = false;

// isListWndHooksEnabled gates the three CListWnd detours (GetItemIcon, GetItemText,
// SetColumnJustification). OFF: the multiclass name/level columns render stock and this DLL
// never touches an item-window cell string - used to tell whether a client crash comes from
// these hooks or from the client itself.
bool isListWndHooksEnabled = true;

// isStackOverflowCaptureEnabled reserves stack for the exception dispatcher
// (SetThreadStackGuarantee) so a 0xC00000FD stack overflow can actually run the handler
// above. Without the reserve the handler has no stack to run on and never produces a
// capture - that is why the overflow branch of the crash logger stayed silent.
bool isStackOverflowCaptureEnabled = false;

// isFoodDrinkSpamDisabled if set to true will stop you are hungry/thirsty messages to display on client. If server side isn't disabled, you can still get negative effects.
bool isFoodDrinkSpamDisabled = false;

// isMQ2PreventionEnabled if set to true will do basic prevention of mq2 by randomizing the version string, primitive anticheat
bool isMQ2PreventionEnabled = false;

// isSpellDataCRCEnabled if set to true will send spell data to the server as a CRC check, needs a server side modification not yet supported by eqemu master
bool isSpellDataCRCEnabled = false;

// isCombatDamageDoubleAppliedFixEnabled if set to true fixes a bug in rof2 where combat damage applied to client state is applied twice.
// it is the main cause of players falling unconsious while the server still thinks they're alive
// also can help with bouncing healthbar issues
bool isCombatDamageDoubleAppliedFixEnabled = false;

// isChecksumFixEnabled if set to true will override the normal checksum logic, if your server is not supporting checksums, can be left false
bool isChecksumFixEnabled = false;

// isOldModelHorseSupportEnabled if set to true enables horses while using old models
// quality of life for those that don't enjoy Luclin models but want their benefits
bool isOldModelHorseSupportEnabled = true;

// isAllowIllegalAugmentsEnabled if set to true will allow inserting augments which create combinations that the player cannot use.
// This allows you to bypass an error of "The result of this combine would be both NO TRADE and unusable by you.". If you don't get this error, unlikely needed.
bool isAllowIllegalAugmentsEnabled = false;

// isAAEnabledAtLvl1 if set to true will bypass the level requirements for purchasing AAs via memory patching
bool isAAEnabledAtLvl1 = true;

// isToggleSpellBookOnScribeEnabled if set to true will automatically open the spell book window when a player
// right-clicks a spell scroll to scribe it. Requires Spells:AllowSpellMemorizeFromItem=true on the server.
// Change the value in Hooks.cpp - Search for SCRIBE_DURATION_MS
bool isToggleSpellBookOnScribeEnabled = true;

// isBardCastBardHookEnabled if set to true keeps the EQ_Character::BardCastBard detour active:
// non-bard spells return early so multiclass bards don't get song toggling / casting interruption.
// Skipping the original for non-songs also suppresses the caster's own cast animation for every
// non-song spell (the source of the "casting animations are broken" report 2026-11-06). While the
// surgical fix is pending this is disabled and the detour passes every cast to the original.
// Change the value in Hooks.cpp - Search for isBardCastBardHookEnabled



// **** ITEM *******

// areDefaultShieldsIgnored if set to true will ignore default shields and only honor custom shields listed
bool areDefaultShieldsIgnored = false;

// areCustomShieldsEnabled if set to true will allow the shields defined in Shields[] to be injected in game
bool areCustomShieldsEnabled = false;
static int Shields[] = {
    123,
};


// ***** NPC *******

// areCustomNPCsEnabled if set to true will allow the NPCs defined in NPCs[] to be injected in game
bool areCustomNPCsEnabled = false;

// areRetroRacesEnabled if set to true remaps the race->model table at registration time
// (CRaceGenderInfoManager::AddRaceGender) for clients in classic/old-models mode:
// froglok 330 renders as the classic froglok (FRO), drakkin 522 as sarnak (SRW), and
// vah shir 130 as kerran (CPM/CPF). AllLuclinPcModelsOff=TRUE flips all three; vah shir
// additionally honors its own UseLuclinVahShirMale/Female keys (the stock client
// special-cases 130 before the master switch). New-models clients keep standard models.
// Requires the matching code registrations in the client's GlobalLoad_chr.txt files.
bool areRetroRacesEnabled = true;

// NPC Entry:
// raceID is the index. If it's a new NPC, start at 733. You'll need to update the rule NPC:MaxRaceID
// GenderID ranges from 0 to 2 usually
// modelName is the race's shortname tag
// raceMask is a range of flags, typically using 8 is safe for most NPCs, but e.g. 1 = drivable boat, 2 = ridable boat, etc
// dbStrID if left to 1 reverts to raceID as it's ID, otherwise you can custom set one, and it'll look up dbStr for info
static NPCEntry NPCs[] = {
    // raceID, genderID, modelName, raceMask, dbStrID
    NPCEntry(0, 0, "DUMMY", 0, 0),
};

// areCustomAnimationsEnabled if set to true will allow custom animations defined in Animations[] to be injected in game
// NOTE: Must be exactly 2 or 3 characters long, e.g. "BET" or "OK", if only 2 characters, it will replace the first 2 characters of the animation
bool areCustomOldAnimationsEnabled = false;
static AnimationEntry CustomAnimations[] = {
    // originalName, replacementName
    AnimationEntry("DA", "DW"),
};

// ***** ZONE *******

// areCustomZonesEnabled if set to true will allow custom zones defined in Zones[] to be injected in game (or replaced)
bool areCustomZonesEnabled = false;

static ZoneEntry Zones[] = {
    // zoneType, zoneID, zoneShortName, zoneLongName, eqStrID, zoneFlags2, x, y, z
    ZoneEntry(0, 787, "hollows", "Darkened Hollows", 35154, 4, 0, 0, 0),
};
#endif