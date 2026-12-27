# Solomon Grundy
# Under lvl 50 boss

sub EVENT_SPAWN {
	quest::shout("Grundy smash!");
	quest::moveto(-782, -1319, -43, 0, 1); # was quest::pathto (not a quest function); 1 = keep this as its guard spot
}

sub EVENT_AGGRO {
	quest::shout("Solomon Grundy, born on a Monday!");
}

sub EVENT_DEATH_COMPLETE {
	quest::emote("falls to the ground with a thump..and a couple twitches for good measure");
	quest::signalwith(20260,4); # NPC: ##Jack_Lanturn
}