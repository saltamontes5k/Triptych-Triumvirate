# a drunken Fordel miscreant - Shadow Haven (blessing task 700181)
# Banter from Alla 4832. SpeakWith activity 4 is auto-credited by the engine
# on a plain hail (zone/client.cpp:2822); the wand-click credit and the
# "M'tired." / "Food would be good..." lines live in global/global_player.pl.
# Note: live says they did not answer hails -- answering here is deliberate
# so a hail gives visible feedback instead of silently advancing the task.

my @BANTER = (
    'Fordel rules, Midst drools!',
    'Why fight when we already own you!',
    "It's OK, Midst, sometime you'll get friends. Maybe",
    'Fordel, stop taking all the village idiots!',
    'Does it hurt to be that dumb?',
    'We wore them out from kicking Midst hindquarters!',
    "Midst couldn't invent getting wet if it fell out of a boat!",
    'I thought you had to have a permit to be that ugly!',
);

sub EVENT_SAY {
    return unless $text =~ /hail/i;

    my $i = $client->GetBucket('bless-quell-fordel-hail') || 0;
    quest::say($BANTER[$i % scalar(@BANTER)]);
    $client->SetBucket('bless-quell-fordel-hail', $i + 1);

    if (quest::istaskactivityactive(700181, 4)) {
        quest::say("M'tired.");
        quest::say("Food would be good. I'll go get some.");
    }
}
