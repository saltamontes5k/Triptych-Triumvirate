# a_revealed_skinwalker (variant 2) - "Under Your Skin" encounter.
sub EVENT_DEATH {
	my $true = $qglobals{notd_uys_true} || 0;
	if ($true == 2) {
		quest::updatetaskactivity(620016, 1, 1);
		quest::ze(15, "The true Skinwalker collapses, screaming, as its stolen skin sloughs away!");
		quest::spawn2(1500200079, 0, 0, 20, -30, -3.84, 0) unless $entity_list->GetNPCByNPCTypeID(1500200079); # DB already places the Elder here
	} else {
		quest::ze(15, "The skinwalker was a fake - it bursts into mist!");
		my $fakes = $qglobals{notd_uys_fakes} || 0;
		if ($fakes < 4) {
			quest::setglobal('notd_uys_fakes', $fakes + 1, 7, 'H2');
			quest::spawn2(1500200076, 0, 0, 0, -30, -3.84, 0);
			quest::spawn2(1500200078, 0, 0, 20, -45, -3.84, 0);
		}
	}
}