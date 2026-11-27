sub EVENT_SAY {
	plugin::OfferStandardInstance($zoneln, 1, 72, $zonesn);
}

sub EVENT_SPAWN {
	# The fleet is per-zone npc_types rows (static zone lastnames), but spawn
	# stamps the zone long name onto the nameplate anyway so any row without
	# one still reads "A Little Bird, <Zone>".
	$npc->ChangeLastName($zoneln);

	# Depop inside ANY instance ($instanceid), not just a versioned one: a v0 dz
	# has instanceversion 0 but still hosts the progression memory mob (npc
	# 26000), which is now also named A Little Bird. Keying off instanceversion
	# let the herald stand next to the memory mob and offer an instance where
	# the player expects the subflag.
	if ($instanceid > 0) {
		$npc->Depop();
	}
}
