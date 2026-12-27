# Kalim`Kar the Gold (406000). F148: trades Glowing Obsidian Runes for the Rank III
# spells of levels 71 to 75, one spell a rune.
#
# The runes drop from the raids and named monsters of The Serpent's Spine, but no script
# took them, and 150 of these 151 spells had no other source. The character says which of
# their classes to teach (otherwise he picks one that still has something to learn) and
# gets that class's lowest-level spell they neither know nor carry. Runes he cannot use
# go back to the player.

my $RUNE = 52676;

my @CLASS_NAMES = (
    "Warrior", "Cleric", "Paladin", "Ranger", "Shadow Knight", "Druid", "Monk", "Bard",
    "Rogue", "Shaman", "Necromancer", "Wizard", "Magician", "Enchanter", "Beastlord", "Berserker",
);

# [scroll or tome, spell]
my @LORE = (
    [78039, 9702], [78045, 9708], [78051, 9714], [78172, 9835], [78196, 9859], [78301, 9964],
    [78319, 9982], [78428, 10091], [78431, 10094], [78494, 10157], [78509, 10172], [78572, 10235],
    [78584, 10247], [78596, 10259], [78660, 10323], [78675, 10338], [78758, 10421], [78827, 10490],
    [78833, 10496], [78919, 10582], [78935, 10598], [79023, 10686], [79035, 10698], [79109, 10772],
    [79112, 10775], [79121, 10784], [79222, 10885], [79286, 10949], [79298, 10961], [79362, 11794],
    [78075, 9738], [78078, 9741], [78214, 9877], [78443, 10106], [78512, 10175], [78524, 10187],
    [78599, 10262], [78672, 10335], [78770, 10433], [78846, 10509], [78849, 10512], [78855, 10518],
    [78941, 10604], [78986, 10649], [79055, 10718], [79127, 10790], [79131, 10794], [79253, 10916],
    [79374, 11818], [79428, 11893], [78060, 9723], [78085, 9748], [78094, 9757], [78217, 9880],
    [78226, 9889], [78341, 10004], [78353, 10016], [78356, 10019], [78398, 10061], [78455, 10118],
    [78539, 10202], [78621, 10284], [78681, 10344], [78688, 10351], [78779, 10442], [78782, 10445],
    [78861, 10524], [78870, 10533], [78876, 10539], [78956, 10619], [78959, 10622], [78962, 10625],
    [78974, 10637], [79059, 10722], [79065, 10728], [79071, 10734], [79077, 10740], [79146, 10809],
    [79149, 10812], [79155, 10818], [79231, 10894], [79256, 10919], [79401, 11856], [79434, 11905],
    [78115, 9778], [78130, 9793], [78133, 9796], [78250, 9913], [78259, 9922], [78350, 10013],
    [78368, 10031], [78371, 10034], [78461, 10124], [78467, 10130], [78479, 10142], [78533, 10196],
    [78545, 10208], [78548, 10211], [78627, 10290], [78630, 10293], [78703, 10366], [78709, 10372],
    [78785, 10448], [78882, 10545], [78894, 10557], [78897, 10560], [78983, 10646], [78992, 10655],
    [79027, 10690], [79080, 10743], [79086, 10749], [79176, 10839], [79180, 10843], [79283, 10946],
    [79310, 10973], [79368, 11806], [79377, 11821], [79386, 11833], [79425, 11887], [79449, 11927],
    [79452, 11930], [78145, 9808], [78148, 9811], [78151, 9814], [78157, 9820], [78268, 9931],
    [78271, 9934], [78280, 9943], [78383, 10046], [78392, 10055], [78395, 10058], [78470, 10133],
    [78666, 10329], [78722, 10385], [78797, 10460], [78800, 10463], [78806, 10469], [78821, 10484],
    [78879, 10542], [78998, 10661], [79001, 10664], [79013, 10676], [79093, 10756], [79105, 10768],
    [79186, 10849], [79198, 10861], [79237, 10900], [79262, 10925], [79289, 10952], [79313, 10976],
    [79431, 11899],
);

# What the character can still learn as this class (0 Warrior to 15 Berserker), lowest level first.
sub LoreLeft {
    my ($class, %given) = @_;
    my @left;
    foreach my $entry (@LORE) {
        my ($item, $spell_id) = @{$entry};
        my $spell = quest::getspell($spell_id) or next;
        my $level = $spell->GetClasses($class);
        next if $level < 1 || $level > 253 || $given{$item};
        next if quest::IsDiscipline($spell_id) ? $client->HasDisciplineLearned($spell_id) : $client->HasSpellScribed($spell_id);
        next if $client->CountItem($item) > 0;
        push @left, [$level, $item, $spell_id];
    }
    return sort { $a->[0] <=> $b->[0] || $a->[1] <=> $b->[1] } @left;
}

sub PlayerClasses {
    my $bits = $client->GetClassesBitmask();
    return grep { $bits & (1 << $_) } (0 .. 15);
}

sub EVENT_SAY {
    if ($text =~ /hail/i) {
        quest::say("The dragons of my clutch wrote their spells in obsidian, $name, and Mayong's court carried every tablet off. Bring me a Glowing Obsidian Rune and I will read it to you: the third and highest form of a spell your calling learns between its seventy-first and seventy-fifth year.");
        my @offers;
        foreach my $class (PlayerClasses()) {
            my @left = LoreLeft($class);
            push @offers, quest::saylink($CLASS_NAMES[$class], 1) . " (" . scalar(@left) . ")" if @left;
        }
        if (@offers) {
            quest::whisper("Whose spells do you want? " . join(", ", @offers));
        } else {
            quest::whisper("You already hold every one of those spells that your classes can learn.");
        }
        return;
    }

    foreach my $class (PlayerClasses()) {
        next unless $text =~ /^\s*\Q$CLASS_NAMES[$class]\E\s*$/i;
        my @left = LoreLeft($class);
        if (@left) {
            $client->SetEntityVariable("kalimkar_class", $class);
            quest::whisper("The $CLASS_NAMES[$class]'s spells it is. The next rune you hand me teaches " . quest::getspellname($left[0][2]) . ".");
        } else {
            quest::whisper("You already hold every spell of that calling I could read to you.");
        }
        return;
    }
}

sub EVENT_ITEM {
    my @classes = PlayerClasses();
    my $chosen = $client->GetEntityVariable("kalimkar_class");
    if (defined $chosen && $chosen =~ /^\d+$/) {
        @classes = ((grep { $_ == $chosen } @classes), (grep { $_ != $chosen } @classes));
    }

    my %given;
    while (1) {
        my $next;
        foreach my $class (@classes) {
            my @left = LoreLeft($class, %given);
            if (@left) {
                $next = $left[0];
                last;
            }
        }
        if (!$next) {
            quest::whisper("There is no spell left that I could read to you. Keep your rune, or give it to a friend.") if !%given && ($itemcount{$RUNE} || 0) > 0;
            last;
        }
        # Only take a rune once there is something to give for it.
        last unless plugin::check_handin(\%itemcount, $RUNE => 1);
        $given{$next->[1]} = 1;
        $client->SummonItem($next->[1]);
        quest::whisper("The rune cools and goes dark in my claw. Take this: " . quest::getspellname($next->[2]) . ".");
    }
    plugin::return_items(\%itemcount);
}
