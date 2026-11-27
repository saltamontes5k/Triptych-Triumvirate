# a drunken Midst miscreant - Shadow Haven (blessing task 700181)
# Banter from Alla 4832. SpeakWith activity 5 is auto-credited by the engine
# on a plain hail (zone/client.cpp:2822); the wand-click credit and the
# "Me too. Hungry" / "Yeah, eggs. Maybe some potatoes." lines live in
# global/global_player.pl. Answering hails is deliberate here so a hail gives
# visible feedback instead of silently advancing the task.

my @BANTER = (
    'I just found something that reminded me of your faces....it was really really ugly!',
    'That must have been a mirror!',
    'You have confused us with your mothers!',
    'The only thing Fordel owns is bills!',
    "Any friend of Fordel's is....dumb!",
    'I heard it only took you three tries to get your boots on this morning. Good job!',
    'You just keep inventing new kinds of stupid!',
    'I saw something stupid today, and I saw a Fordel... but I\'m repeating myself.',
    'Not as much as it hurts to look at you!',
    'We had to steal yours!',
);

sub EVENT_SAY {
    return unless $text =~ /hail/i;

    my $i = $client->GetBucket('bless-quell-midst-hail') || 0;
    quest::say($BANTER[$i % scalar(@BANTER)]);
    $client->SetBucket('bless-quell-midst-hail', $i + 1);

    if (quest::istaskactivityactive(700181, 5)) {
        quest::say('Me too. Hungry');
        quest::say('Yeah, eggs. Maybe some potatoes.');
    }
}
