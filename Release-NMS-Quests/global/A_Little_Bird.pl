sub EVENT_SAY {
	# The herald's own voice: bird-themed, but distinct from the newbie
	# greeter (bazaar/A_Little_Bird.pl), which also answers to this name.
	if ($text =~ /hail/i) {
		quest::emote("tilts its head as if listening to a distant song");
		quest::say("The song on the wind carries your name, $name. If you would test yourself against this place, say the word and I will open the way.");
	}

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
