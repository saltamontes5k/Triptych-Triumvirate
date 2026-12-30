# Named exactly as the NPC (fork fix F122): as Lossenmachar.pl it never loaded.
sub EVENT_DEATH_COMPLETE {
	quest::signalwith(215461, 5);#Signal to #Dust_Trigger
}