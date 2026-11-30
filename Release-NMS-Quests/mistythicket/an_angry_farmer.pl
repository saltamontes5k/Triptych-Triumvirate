# an angry farmer - Misty Thicket (blessing task 700181, Quellious' Favor)
# Hand them a Strawberry-Jumjum Pie (976221) to calm them down; the pie is taken.
# Farmer dialogue from Alla 4832 ("Peace and Understanding - Quellious' Favor").

my @PIE_LINES = (
    'Mmmm, pie...',
    'Pie!',
    'Pie? For me?',
    'Oh boy, pie!',
    'I love pie!',
);

sub EVENT_SAY {
    return unless $text =~ /hail/i;
    if ($client->IsTaskActive(700181)) {
        quest::say("Get off my land! The Fordel ruined my crops and the Midst took my timber, and now strangers come to gawk! Unless... unless you have [" . quest::saylink("pie") . "]?");
    } else {
        quest::say("Mind your own business, stranger.");
    }
}

sub EVENT_ITEM {
    if (plugin::check_handin(\%itemcount, 976221 => 1)) {
        my $i = $client->GetBucket('bless-quell-farmer-pie') || 0;
        quest::say($PIE_LINES[$i % scalar(@PIE_LINES)]);
        $client->SetBucket('bless-quell-farmer-pie', $i + 1);
        $client->UpdateTaskActivity(700181, 2, 1) if $client->IsTaskActive(700181);
    }
    else {
        plugin::return_items(\%itemcount);
    }
}
