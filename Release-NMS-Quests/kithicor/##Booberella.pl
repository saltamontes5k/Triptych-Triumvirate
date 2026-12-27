# Booberella
# Under lvl 40 boss

sub EVENT_SPAWN {
	quest::shout("Boobs..");
	quest::moveto(-782, -1319, -43, 0, 1); # was quest::pathto (not a quest function); 1 = keep this as its guard spot
}

sub EVENT_DEATH_COMPLETE {
	quest::say("We'll be right back! Then you can see more of my booooooobs!");
	quest::signalwith(20260,3); # NPC: ##Jack_Lanturn
}