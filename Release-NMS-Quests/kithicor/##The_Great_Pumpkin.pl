# The Great Pumpkin
# lvl 70 boss

sub EVENT_SPAWN {
	quest::shout("Muahaha!");
	quest::moveto(-782, -1319, -43, 0, 1); # was quest::pathto (not a quest function); 1 = keep this as its guard spot
}

sub EVENT_DEATH_COMPLETE {
	quest::say("DAMN YOU CHARLIE BROWN! YOU RATTED ME OUT!");
	quest::signalwith(20260,6); # NPC: ##Jack_Lanturn
}