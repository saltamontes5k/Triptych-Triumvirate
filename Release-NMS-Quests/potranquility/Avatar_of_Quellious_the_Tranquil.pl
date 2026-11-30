# the Avatar of Quellious -- Rank II "Deity Favor" giver (blessing tree 210).
# Task assignment + flavor only: the rank is granted by EVENT_TASK_COMPLETE ->
# plugin::BlessingGrantRank (single-authority design). Opening and closing
# dialogue from Alla 4832 ("Peace and Understanding - Quellious' Favor").

my $TREE = 210;

sub _bless_give {
    my ($client, $item, $charges) = @_;
    return if $client->GetBucket("bless-gave-$item");
    $client->SummonItem($item, $charges || 1);
    $client->SetBucket("bless-gave-$item", 1);
}

sub EVENT_SAY {
    my $deity = plugin::BlessingCheckDeity($client);
    my $rank  = plugin::BlessingRank($client);
    return unless $text =~ /hail/i;

    # Activity 6 (return) is a SpeakWith, auto-credited by the engine right
    # after this handler runs, so the rank is still 1 here. Say the canonical
    # closing line now rather than waiting for a later hail.
    if (quest::istaskactivityactive(700181, 6)) {
        plugin::Whisper("You have helped spread peace and understanding through the lands of Norrath, for now. There will always be violence, but you have stopped much of it this day.");
        return;
    }

    if ($rank < 1) {
        plugin::Whisper("First kindle your devotion at the Keeper of Devotion in The Bazaar, $name.");
    } elsif ($rank >= 2) {
        plugin::Whisper("Peace spreads where patience is sown. Be tranquil, child.");
        plugin::Whisper("You have helped spread peace and understanding through the lands of Norrath, for now. There will always be violence, but you have stopped much of it this day.");
    } elsif (!(plugin::BlessingIsAgnostic($deity) || $deity == $TREE)) {
        plugin::Whisper("The god I serve is not the god that binds you, $name.");
    } elsif (plugin::BlessingAssignRank2($client, $TREE)) {
        plugin::Whisper("Beautiful, isn't it?");
        plugin::Whisper("This little pool. I'd forgotten how peaceful it is to watch this pool and listen to the weavers weave. If only I could continue.");
        plugin::Whisper("You mean you don't feel it? No... no, you wouldn't. There are disturbances in the world below, and they need my influence.");
        plugin::Whisper("Why, to stop them, of course. Tranquility is so very fleeting. Without constant vigilance peace would never be maintained. Without a champion I must go there myself.");
        plugin::Whisper("I thank you for your offer.");
        _bless_give($client, 976213, 1);
        _bless_give($client, 976221, 12);
        plugin::Whisper("Anger burns across Norrath. Take my wand and these pies, and bring the hot tempers peace.");
    } else {
        plugin::Whisper("Your task is already upon you, $name. See it done.");
    }
}
