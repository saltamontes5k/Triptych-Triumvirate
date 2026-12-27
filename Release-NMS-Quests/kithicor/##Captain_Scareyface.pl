# Captain_Scareyface
# Under lvl 30 boss

sub EVENT_SPAWN {
	quest::shout("Booga Booga Booga!");
	quest::moveto(-782, -1319, -43, 0, 1); # was quest::pathto (not a quest function); 1 = keep this as its guard spot
}

sub EVENT_DEATH_COMPLETE {
	quest::say("Church..the AI..its gone");
	quest::signalwith(20260,2); # NPC: ##Jack_Lanturn
}