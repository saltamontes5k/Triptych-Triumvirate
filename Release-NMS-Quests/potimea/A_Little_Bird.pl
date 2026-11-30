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

	# The Forsaken Hourglass (potimea version 9) is itself an instance boot, but
	# this herald is its zone furniture and stays: v389 plants it on the tower
	# top as the anchor for the personal-instance offer and whatever follows.
	# No other potimea boot has a spawn row for this npc, so the fleet's depop
	# rule still holds for any future rows (static/farming instances must not
	# carry a herald).
	# Same rule as global/A_Little_Bird.pl: depop inside any instance ($instanceid),
	# except the Forsaken Hourglass boot (v9), whose herald is zone furniture.
	if ($instanceid > 0 && $instanceversion != 9) {
		$npc->Depop();
	}
}
