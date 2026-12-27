# Void Legion defense controller - Kithicor Forest (invisible).
# Runs the waves for "Out With the Old" (task 620017):
#   signal 1  = start (from A_Silly_Puppet)
#   signal 2  = wave mob died
#   signal 99 = The Legion Commander of the Void died
# Second pass (F124): the signals arrive with no player attached, so each step
# is credited to the players the puppet recorded in "participants". After the
# commander dies the controller goes back to idle, so another defense can start
# without a zone restart, and a timeout also clears a commander still standing.
# Waves spawn near the Rivervale trail at ~(1068, 1250).
# Halloween ids are 1500200xxx: commander 080, legionnaire 081, bloodmage 082,
# ravager 083 (the old 600200xx ids were one higher and no longer exist).
sub EVENT_SPAWN {
	reset_defense();
}

sub reset_defense {
	$npc->SetEntityVariable("state", "0");
	$npc->SetEntityVariable("kills", "0");
	$npc->SetEntityVariable("participants", "");
}

# Credits every recorded participant who is in the zone, on the task and at this step.
sub credit_step {
	my $step = shift;
	foreach my $id (split(/,/, $npc->GetEntityVariable("participants") || "")) {
		my $c = $entity_list->GetClientByCharID($id);
		next unless $c && $c->IsTaskActive(620017) && $c->IsTaskActivityActive(620017, $step);
		$c->UpdateTaskActivity(620017, $step, 1);
	}
}

sub spawn_wave1 {
	quest::ze(15, "The mist thickens - the Void Legion marches on Rivervale!");
	foreach my $s ([1040,1230,110.95],[1090,1235,117.09],[1045,1280,111.56],[1095,1275,117.7]) {
		quest::spawn2(1500200081, 0, 0, $s->[0], $s->[1], $s->[2], 0);
	}
}

sub spawn_wave2 {
	quest::ze(15, "A second wave shoulders through the mist, bloodmages chanting behind it!");
	foreach my $s ([1040,1230,110.95],[1090,1235,117.09]) { quest::spawn2(1500200081, 0, 0, $s->[0], $s->[1], $s->[2], 0); }
	foreach my $s ([1055,1250,112.79],[1080,1250,115.86]) { quest::spawn2(1500200082, 0, 0, $s->[0], $s->[1], $s->[2], 0); }
	quest::spawn2(1500200083, 0, 0, 1068, 1260, 114.39, 0);
}

sub spawn_wave3 {
	quest::ze(15, "The mist parts - The Legion Commander of the Void has come for the trail himself!");
	quest::spawn2(1500200080, 0, 0, 1068, 1270, 114.39, 0);
	quest::spawn2(1500200083, 0, 0, 1040, 1265, 110.95, 0);
	quest::spawn2(1500200083, 0, 0, 1095, 1265, 117.7, 0);
}

sub cleanup_wave {
	my $with_commander = shift;
	my @types = (1500200081, 1500200082, 1500200083);
	push @types, 1500200080 if $with_commander;
	foreach my $tid (@types) {
		for (my $tries = 0; $tries < 24; $tries++) {
			my $m = $entity_list->GetNPCByNPCTypeID($tid);
			last if !$m;
			$m->Depop();
		}
	}
}

sub EVENT_SIGNAL {
	my $state = $npc->GetEntityVariable("state") || "0";
	my $kills = $npc->GetEntityVariable("kills") || "0";
	if ($signal == 1) {
		if ($state eq "0") {
			$npc->SetEntityVariable("state", "1");
			$npc->SetEntityVariable("kills", "0");
			spawn_wave1();
			quest::settimer("notd_wave", 900);
		}
	}
	elsif ($signal == 2) {
		$kills++;
		$npc->SetEntityVariable("kills", $kills);
		if ($state eq "1" && $kills >= 4) {
			credit_step(0);
			$npc->SetEntityVariable("state", "2");
			$npc->SetEntityVariable("kills", "0");
			spawn_wave2();
		}
		elsif ($state eq "2" && $kills >= 5) {
			credit_step(1);
			$npc->SetEntityVariable("state", "3");
			$npc->SetEntityVariable("kills", "0");
			spawn_wave3();
		}
	}
	elsif ($signal == 99) {
		return unless $state eq "3";
		credit_step(2);
		quest::ze(15, "The Legion Commander falls, and the mist recoils!");
		quest::stoptimer("notd_wave");
		cleanup_wave();
		reset_defense();
	}
}

sub EVENT_TIMER {
	if ($timer eq "notd_wave") {
		quest::stoptimer("notd_wave");
		if (($npc->GetEntityVariable("state") || "0") ne "0") {
			quest::ze(15, "The mist withdraws, taking its legion with it. The tale waits for braver souls.");
			cleanup_wave(1);
			reset_defense();
		}
	}
}
