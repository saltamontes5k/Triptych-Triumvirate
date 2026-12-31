#ifndef DEITY_BLESSINGS_H
#define DEITY_BLESSINGS_H

#include "../common/types.h"

class Mob;
namespace perlbind { class package; }

// Zone-side deity blessing subsystem. All blessing-specific C++ lives here:
// the twinproc helper, the blessing proc context, and the script bindings.
namespace DeityBlessings {

	// Re-run the wielded weapon's combat proc for the given hand (the blessing
	// "twinproc" action). The Mob member wrapper (Mob::DoWeaponProc) is defined
	// in deity_blessings.cpp; this free function is what the Perl binding calls.
	void DoWeaponProc(Mob *self, Mob *on, uint16 hand);

	// Zone-side replacement for the old ProcHint entity variable: while a
	// blessing-triggered weapon proc executes, this context is active for the
	// triggering mob. Any proc-crit/classification logic that belongs to the
	// blessing path lives here instead of in shared engine files.
	void SetProcContext(Mob *mob, bool active);
	bool InProcContext(const Mob *mob);

	// Registers the blessing script bindings on the Mob Perl package
	// (called once from perl_register_mob).
	void RegisterPerlBindings(perlbind::package &package);
}

#endif // DEITY_BLESSINGS_H
