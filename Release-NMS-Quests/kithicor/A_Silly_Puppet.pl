# A Silly Puppet - Kithicor Forest, beside Cathil.
# Entry for "Out With the Old" (task 620017): hand in Bristlebane's Ticket of
# Admission (85062) to start the Void Legion defense event.
# Seasonal (peq_halloween); spawn is flag-gated.
sub EVENT_SAY {
	if (!quest::is_content_flag_enabled('peq_halloween')) {
		return;
	}
	if ($text=~/hail/i) {
		quest::say("TICKET! TICKET! Hand over Bristlebane's Ticket of Admission and [imagine] the old war!");
		if (quest::istaskactive(620017)) { quest::say("The Legion is already afoot - defend the trail!"); }
	}
	elsif ($text=~/imagine/i) {
		quest::say("Give me the ticket, give me the ticket! Then watch the mist!");
	}
}

# The defense controller credits the players recorded here, because its
# signals arrive with no player attached: the ticket giver, and any group member
# in the zone who also has the task (F124, second pass).
sub defense_participants {
	my %ids = ($client->CharacterID() => 1);
	my $group = $client->GetGroup();
	if ($group) {
		for (my $i = 0; $i < 6; $i++) {
			my $member = $group->GetMember($i);
			next unless $member && $member->IsClient();
			my $c = $member->CastToClient();
			$ids{$c->CharacterID()} = 1 if $c->IsTaskActive(620017);
		}
	}
	return join(",", sort { $a <=> $b } keys %ids);
}

sub EVENT_ITEM {
	# One defense at a time: the ticket starts one only when the controller is
	# idle. A player whose earlier defense timed out still has the task and may
	# start again; a player with the waves done goes to Cathil instead.
	my $controller = $entity_list->GetNPCByNPCTypeID(1500200084);
	my $idle = $controller && ($controller->GetEntityVariable("state") || "0") eq "0";
	my $done = quest::istaskactivityactive(620017, 3);
	if ($itemcount{85062} >= 1 && quest::is_content_flag_enabled('peq_halloween') && $idle && !$done && plugin::check_handin(\%itemcount, 85062 => 1)) {
		quest::assigntask(620017) unless quest::istaskactive(620017);
		$controller->SetEntityVariable("participants", defense_participants());
		quest::say("*The puppet's jaw clacks wildly* ONCE UPON A TIME the Void Legion came for Rivervale - and HERE THEY COME! Repel them! WAVE AFTER WAVE! And mind the one with the big hat!");
		# signalwith: quest::signal's second argument is a delay, so it sent signal 0
		quest::signalwith(1500200084, 1);
	}
	else {
		if ($itemcount{85062} && $done) {
			quest::say("You already lived the tale! Take the Void Artifact to Cathil!");
		} elsif ($itemcount{85062} && $controller && !$idle) {
			quest::say("The Legion is already afoot - wait for this tale to end, then try me again!");
		}
		plugin::return_items(\%itemcount);
	}
}
