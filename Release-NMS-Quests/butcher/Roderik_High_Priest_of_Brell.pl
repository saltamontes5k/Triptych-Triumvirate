# Roderik, High Priest of Brell -- Rank II "Deity Favor" giver (blessing tree 202).
# Task assignment, delivery hand-in + flavor: the rank is granted by EVENT_TASK_COMPLETE ->
# plugin::BlessingGrantRank (single-authority design).

my $TREE = 202;

sub _bless_give {
    my ($client, $item, $charges) = @_;
    return if $client->GetBucket("bless-gave-$item");
    $client->SummonItem($item, $charges || 1);
    $client->SetBucket("bless-gave-$item", 1);
}

# The task system credits a Deliver step before EVENT_ITEM fires. Consume only
# the copies it just credited; the global NPC EVENT_ITEM always exists, so the
# engine's "no local handler" task-delivery removal never runs and whatever is
# left in the bucket would be returned with the catch-all "no need" line.
sub _bless_consume_delivered {
    my ($itemcount) = @_;
    my %delivered;
    for my $slot (1 .. 4) {
        my $inst = plugin::val("item${slot}_inst");
        next unless $inst;
        my $used = $inst->GetTaskDeliveredCount();
        $delivered{$inst->GetID()} += $used if $used > 0;
    }
    return 0 unless %delivered;
    return plugin::check_handin($itemcount, %delivered);
}

sub EVENT_SAY {
    my $deity = plugin::BlessingCheckDeity($client);
    my $rank  = plugin::BlessingRank($client);
    return unless $text =~ /hail/i;
    if ($rank < 1) {
        plugin::Whisper("First kindle your devotion at the Keeper of Devotion in The Bazaar, $name.");
    } elsif ($rank >= 2) {
        plugin::Whisper("Brell keeps your seat warm at his table, friend.");
    } elsif (!(plugin::BlessingIsAgnostic($deity) || $deity == $TREE)) {
        plugin::Whisper("The god I serve is not the god that binds you, $name.");
    } elsif (plugin::BlessingAssignRank2($client, $TREE)) {
            _bless_give($client, 976217, 1);
        plugin::Whisper("A feast for the Underfather! Take my party plans and craft each dish with care.");
    } else {
        plugin::Whisper("Your task is already upon you, $name. See it done.");
    }
}

sub EVENT_ITEM {
    _bless_consume_delivered(\%itemcount);
}
