# SoD theme fidelity (themeOceangreen): "you can't zone into Blackburrow
# without a task active". A non-GM arriving without an active Blackburrow
# task is bounced back to the Oceangreen Hills side of the zone line.
#
# Allowed tasks:
#   303005 Beat the Blackburrow Boss
#   303080 Freedom!
#   303081 Disrupting the Ritual
#   303106 Summary Execution
#   303107 What Evil Lurks in the Hearts of Gnolls?
#   303108 Send the Message
#   303109 Invading the Invaders
#      the seven tasks whose task_activities zones include oldblackburrow.
#   303116 Run to Daylight
#      giver Guard Ellery (468057) is physically inside oldblackburrow, so a
#      player holding his task must be allowed back in.
sub EVENT_ENTERZONE {
    my $client = shift;
    return if $client->GetGM();

    for my $task_id (303005, 303080, 303081, 303106, 303107, 303108,
                     303109, 303116) {
        return if $client->IsTaskActive($task_id);
    }

    $client->Message(13, "Blackburrow is sealed. Only those carrying an active task may pass into the gnoll stronghold.");
    $client->MovePC(466, -996, 3414, 8, 0);   # back to the Oceangreen Hills zone line
    return 0;
}
