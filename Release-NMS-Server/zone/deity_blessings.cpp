#include "../common/features.h"
#include "deity_blessings.h"

#include "mob.h"
#include "client.h"

#ifdef EMBPERL_XS_CLASSES
#include "embperl.h"
#endif

#include <unordered_set>

namespace {
	std::unordered_set<const Mob *> g_proc_context;
}

void DeityBlessings::SetProcContext(Mob *mob, bool active)
{
	if (!mob) {
		return;
	}
	if (active) {
		g_proc_context.insert(mob);
	} else {
		g_proc_context.erase(mob);
	}
}

bool DeityBlessings::InProcContext(const Mob *mob)
{
	return mob && g_proc_context.find(mob) != g_proc_context.end();
}

// Moved out of attack.cpp: the blessing twinproc helper used to live next to
// TryWeaponProc there. Keep all blessing-specific C++ in this module.
void Mob::DoWeaponProc(Mob *on, uint16 hand)
{
	if (!on || !on->IsNPC() || on->GetOwnerID()) {
		return;
	}

	const EQ::ItemInstance *inst = GetInv().GetItem(hand);
	if (!inst) {
		return;
	}

	const EQ::ItemData *weapon = inst->GetItem();
	if (!weapon) {
		return;
	}

	DeityBlessings::SetProcContext(this, true);
	TryWeaponProc(inst, weapon, on, hand);
	DeityBlessings::SetProcContext(this, false);
}

void DeityBlessings::DoWeaponProc(Mob *self, Mob *on, uint16 hand)
{
	if (self) {
		self->DoWeaponProc(on, hand);
	}
}

#ifdef EMBPERL_XS_CLASSES
static void Perl_Mob_DoWeaponProc(Mob *self, Mob *on) // @categories Script Utility
{
	DeityBlessings::DoWeaponProc(self, on, EQ::invslot::slotPrimary);
}

static void Perl_Mob_DoWeaponProc(Mob *self, Mob *on, uint16 hand) // @categories Script Utility
{
	DeityBlessings::DoWeaponProc(self, on, hand);
}
#endif

void DeityBlessings::RegisterPerlBindings(perlbind::package &package)
{
#ifdef EMBPERL_XS_CLASSES
	package.add("DoWeaponProc", static_cast<void(*)(Mob*, Mob*)>(&Perl_Mob_DoWeaponProc));
	package.add("DoWeaponProc", static_cast<void(*)(Mob*, Mob*, uint16)>(&Perl_Mob_DoWeaponProc));
#else
	(void)package;
#endif
}
