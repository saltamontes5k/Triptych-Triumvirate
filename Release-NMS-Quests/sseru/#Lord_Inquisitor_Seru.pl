sub EVENT_AGGRO {

quest::stoptimer(1);
quest::settimer(1,3000);


}

sub EVENT_DEATH_COMPLETE {

quest::stoptimer(1);

}

sub EVENT_TIMER {
	# Timer 1 fires 50 minutes after aggro, then timer 2 every 10 minutes.
	if ($timer == 1 || $timer == 2) {
		if ($npc->IsEngaged()) {
			# still fighting: check again in 10 minutes
			quest::stoptimer(1);
			quest::settimer(2,600);
		}
		else {
			# the fight ended without a kill: swap in the copy that stays in the time chamber
			quest::stoptimer($timer);
			quest::spawn2(159691,0,0,$x,$y,$z,$h); # NPC: #Lord_Inquisitor_Seru_
			quest::depop();
		}
	}
}
