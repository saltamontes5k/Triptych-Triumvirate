# Helper NPC for blessing task 700190 (flavor + on-demand doppelgangers).
# Completion is granted by EVENT_TASK_COMPLETE -> plugin::BlessingGrantRank.
#
# The three doppelgangers are not static spawns: Togg Purk summons the one the
# player needs, and only for a player actually on the task. They are ogre
# clones of Togg (npc_types appearance), not the human models they used to be,
# and each appears as its own task step comes up.

my $TASK = 700190;

# [activity that has to be reported first, its kill activity, npc id, x, y, z, heading]
my @DOPP = (
    [1, 2, 344292, 483.0, 69.0, 6.0, 214.0],   # a Doppleganger
    [3, 4, 344293, 485.0, 83.0, 6.0, 168.0],   # a Fierce Doppleganger
    [5, 6, 344294, 463.0, 71.0, 6.0,  48.0],   # a Raging Doppleganger
);

my %DOPP_SAY = (
    344292 => "My first likeness waits nearby. Kill it, then tell me.",
    344293 => "The second likeness wakes at my word. Kill it, then tell me.",
    344294 => "The last of my likenesses. Kill it, and war will know your name.",
);

sub _dopp_alive {
    my ($npc_id) = @_;
    return $entity_list->GetMobByNpcTypeID($npc_id) ? 1 : 0;
}

sub EVENT_SAY {
    return unless $text =~ /hail/i;
    unless ($client->IsTaskActive($TASK)) {
        plugin::Whisper("Strong arms, strong heart. The Avatar will hear of this.");
        return;
    }

    # The task steps run in order: report/kill pairs, then the Avatar. Summon the
    # likeness the player is about to need, never all three at once.
    for my $d (@DOPP) {
        my ($report_activity, $kill_activity, $npc_id, $x, $y, $z, $heading) = @$d;
        my $reporting = $client->IsTaskActivityActive($TASK, $report_activity);
        next unless $reporting || $client->IsTaskActivityActive($TASK, $kill_activity);

        unless (_dopp_alive($npc_id)) {
            quest::spawn2($npc_id, 0, 0, $x, $y, $z, $heading);
        }
        plugin::Whisper($DOPP_SAY{$npc_id});
        return;
    }

    plugin::Whisper("You have done what war asks of you, $name. Return to the Avatar of Rallos Zek.");
}
