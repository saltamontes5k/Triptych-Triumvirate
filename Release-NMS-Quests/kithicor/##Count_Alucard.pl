# Dracula
# Under lvl 60 boss

sub EVENT_SPAWN {
	quest::shout("I sense...mortals");
	quest::moveto(-782, -1319, -43, 0, 1); # was quest::pathto (not a quest function); 1 = keep this as its guard spot
}

sub EVENT_DEATH_COMPLETE {
	quest::say("Haha! Silly mortals! You cannot kill me! I'm immor...");
	quest::signalwith(20260,5); # NPC: ##Jack_Lanturn
}