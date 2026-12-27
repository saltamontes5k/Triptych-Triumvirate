# Casper
# Under lvl 20 boss

sub EVENT_SPAWN {
	quest::shout("Casper! The Crazy Ghost! Coming to kill you all!");
	quest::moveto(-782, -1319, -43, 0, 1); # was quest::pathto (not a quest function); 1 = keep this as its guard spot
}

sub EVENT_DEATH_COMPLETE {
	quest::say("You don't want to be my friend?");
	quest::signalwith(20260,1); # NPC: ##Jack_Lanturn
}