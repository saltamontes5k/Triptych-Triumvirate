sub EVENT_ITEM {
    my $clientName = $client->GetCleanName();
    my $dbh = plugin::LoadMysql();

    # Token of Shifting Glamour (item 24152) exchange: get random armour ornament
    if (plugin::check_handin(\%itemcount, 24152 => 1)) {
        my $random_result = get_random_armour();
        if ($random_result) {
            plugin::Whisper("Ah, recycling old glamours! An environmentally conscious choice, $clientName. Let me craft something new from these...");
            $client->SummonItem($random_result);
            $dbh->disconnect();
            return;
        }
    }

    # 1-1 glamour recycling: hand in 1 glamour ornament, get 1 random new one
    my $glamour_id = 0;
    foreach my $item_id (keys %itemcount) {
        if ($item_id != 0) {
            my $item_name = quest::getitemname($item_id);
            if ($item_name =~ /^Glamour -/) {
                $glamour_id = $item_id;
                last;
            }
        }
    }

    if ($glamour_id && plugin::check_handin(\%itemcount, $glamour_id => 1)) {
        my $random_result = get_random_armour();
        if (defined $random_result) {
            plugin::Whisper("Done! One glamour exchanged for another. Let's see what the fates have in store...");
            $client->SummonItem($random_result);
            $dbh->disconnect();
            return;
        } else {
            plugin::Whisper("How strange. I seem to have misplaced my crafting tools. Please try again later.");
        }
    }

    # 5000 platinum only - no items required
    if (plugin::check_handin(\%itemcount, "platinum" => 5000)) {
        my $random_result = get_random_armour();
        if ($random_result) {
            plugin::Whisper("Here you are, $clientName! A freshly enchanted Hero Forge armour ornament. Augment it into any piece of armour to change its appearance!");
            $client->SummonItem($random_result);
        } else {
            plugin::Whisper("I seem to have run out of enchanting materials. Please try again later, $clientName.");
        }
        $dbh->disconnect();
        return;
    }

    $dbh->disconnect();
    plugin::return_items(\%itemcount);
}

sub EVENT_SAY {
    my $response = "";
    my $clientName = $client->GetCleanName();

    my $link_services         = "[".quest::saylink("link_services", 1, "services")."]";
    my $link_services_2       = "[".quest::saylink("link_services", 1, "do for you")."]";
    my $link_glamour          = "[".quest::saylink("link_glamour", 1, "Glamour")."]";
    my $link_custom_work      = "[".quest::saylink("link_custom_work", 1, "custom enchantments")."]";
    my $link_triune_of_fate   = "[".quest::saylink("link_triune_of_fate", 1, "Triune of Fate")."]";
    my $link_random_glamour   = "[".quest::saylink("link_random_glamour", 1, "random glamour")."]";
    my $link_pay_triune       = "[".quest::saylink("link_random_glamour", 1, "pay with two Triunes")."]";
    my $link_finest           = "[".quest::saylink("link_emperors_finest", 1, "the Emperor's Finest")."]";

    if($text=~/hail/i) {
        if (!$client->GetBucket("ArmourGlamour")) {
            $response = "Hail, $clientName. You may refer to me as the Purveyor of Armour Glamour, master artificer of cosmetic enchantments!
                        I specialise in Hero Forge armour ornaments - augments that change the appearance of your armour without altering its properties.
                        I can already offer some $link_services. My colleague next door handles weapons; I handle the armour side of things.";
        } else {
            $response = "Welcome back, $clientName. What can I $link_services_2 today? ";
        }
    }

    elsif ($text eq "link_services") {
        $response = "I offer a simple service: for a fee of 5000 platinum coins - or, if you would rather pay in fate, two Triune of Fate - I will enchant a random Hero Forge armour ornament for you.
                    You can then augment that ornament into any piece of armour to change its visual appearance.
                    Coin not your style? You may also $link_pay_triune.
                    I also offer $link_custom_work for those seeking something a little different. This season only, I also cut $link_finest.";
        $client->SetBucket("ArmourGlamour", 1);
    }

    elsif ($text eq "link_glamour") {
        $response = "Simply hand me 5000 platinum coins and I will produce a random Hero Forge armour ornament for you. No other materials needed!
                    Coin not your style? You may also $link_pay_triune.
                    You can then augment that ornament into any piece of armour to change its visual appearance.
                    If you already have a glamour ornament you no longer want, hand it back to me and I'll trade it for a different random one!";
    }

    elsif ($text eq "link_custom_work") {
        $response = "I can produce an armour ornament of remarkable and unique nature, based upon whatever design my muse conjures.
                    There is no predicting what cosmetic enchantment may be produced! I will only embark upon this artistic work in exchange
                    for two $link_triune_of_fate, however. Would you like me to produce a $link_random_glamour for you?";
    }

    elsif ($text eq "link_emperors_finest") {
        my @pieces;
        for my $piece_id (990230 .. 990238) {
            push @pieces, "[".quest::saylink("ef_" . $piece_id, 1, quest::getitemname($piece_id))."]";
        }
        $response = "The Emperor's Finest! Cut from the finest nothing and bound to one slot only.
                    Your armour keeps every point of protection; the world simply stops seeing it.
                    Two $link_triune_of_fate per fitting: " . join(" ", @pieces);
    }

    elsif ($text =~ /^ef_(\d{6})$/) {
        my $piece_id = int($1);
        if ($piece_id < 990230 || $piece_id > 990238) {
            $response = "That is not one of my fittings, $clientName.";
        }
        elsif ($client->GetAlternateCurrencyValue(6) < 2) {
            $response = "I'm sorry, $clientName. You don't have enough Triune of Fate, please return when you have enough to pay me.";
        }
        elsif (plugin::SpendTriuneOfFate($client, 2)) {
            $client->SummonItem($piece_id);
            $response = "Cut from the finest nothing. Unquestionably adequate.";
        }
        else {
            $response = "The Triunes would not take. Try again in a moment.";
        }
    }

    elsif ($text eq "link_triune_of_fate") {
        $response = "Three tides turned in your favor, pressed into a single shining drop. Only by great service to the realm can you obtain them.";
    }

    elsif ($text eq "link_random_glamour") {
        my $triune_available = $client->GetAlternateCurrencyValue(6);

        if ($triune_available < 2) {
            $response = "I'm sorry, $clientName. You don't have enough Triune of Fate, please return when you have enough to pay me.";
        } else {
            my $random_result = get_random_armour();

            if ($random_result && plugin::SpendTriuneOfFate($client, 2)) {
                $client->SummonItem($random_result);
            }
        }
    }

    if ($response) {
        plugin::Whisper($response);
    }
}

sub get_random_armour {
    my $dbh = plugin::LoadMysql();

    my $sql = q{
        SELECT id
        FROM items
        WHERE augtype = 1048576
          AND herosforgemodel > 0
          AND name NOT LIKE 'Summoned%'
        ORDER BY RAND()
        LIMIT 1;
    };

    my $sth = $dbh->prepare($sql);
    $sth->execute();

    my $id = $sth->fetchrow();
    if (defined $id) {
        quest::debug("Random Armour Ornament: $id");
    } else {
        $client->Message(13, "ERROR: Unable to retrieve random armour ornament. Seek help on #bugs in Discord.");
    }

    $dbh->disconnect();
    return $id;
}
