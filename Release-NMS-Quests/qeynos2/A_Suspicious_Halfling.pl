# A_Suspicious_Halfling.pl -- Crow's Classic Reels host, Crow's Pub & Casino, North Qeynos.
# The halfling format: whisper-only private output, saylinks for actions, no hand-in
# wager (the cabinet takes bets from carried platinum through the window).
sub EVENT_SAY {
    if ($text =~ /hail/i) {
        quest::whisper("The cabinet hums. One spin starts at 20 platinum, taken from your purse. "
            . quest::saylink("play", 1, "Play Crow Classic Reels") . ", "
            . quest::saylink("pot", 1, "The Murder Pot") . ", "
            . quest::saylink("rules", 1, "Rules") . " or "
            . quest::saylink("time", 1, "Responsible play") . "?");
    }
    elsif ($text =~ /^\s*play\s*$/i) {
        plugin::arcade_start(plugin::arcade_load("crow_reels"), $client, $npc);
    }
    elsif ($text =~ /^\s*pot\s*$/i) {
        my $cp = plugin::crow_pot_get(2);
        quest::whisper("The Murder Pot stands at " . plugin::arcade_commas(int($cp / 1000))
            . " platinum. Five percent of every spin feeds it. Fill the board and it is yours.");
    }
    elsif ($text =~ /^\s*rules\s*$/i) {
        quest::whisper("5 reels, 4 rows, 1,024 ways, no paylines. CROW pays from two. "
            . "3/4/5 eggs = 8/15/20 free games at x2/x3/x5. 2+ feathers = The Molt. "
            . "6+ coins = Shiny Hoard. 20 coins = the Murder Pot. One hour in 24 is the limit.");
    }
    elsif ($text =~ /^\s*time\s*$/i) {
        my $left = plugin::crow_play_remaining($client);
        quest::whisper($left > 0
            ? "The crow allows you $left more minutes in the next 24 hours."
            : "The crow has already collected its hour. Try again and it will collect you.");
    }
}

sub EVENT_ITEM {
    quest::whisper("The cabinet takes its bets from the platinum you carry; hand-ins are not accepted.");
    plugin::return_items(\%itemcount);
}

sub EVENT_TIMER {
    plugin::arcade_on_timer($npc) if $timer eq "arcade";
}

sub EVENT_NMS_WINDOW {
    my %ev = (
        window_id => $nms_window_id, kind => $nms_kind, action => $nms_action,
        value => $nms_value, text => $nms_text,
    );
    plugin::arcade_on_window($client, \%ev);
}
