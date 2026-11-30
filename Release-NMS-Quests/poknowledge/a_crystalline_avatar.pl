# a_crystalline_avatar.pl -- Rank II favor of Veeshan: "Memory in Crystal".
# A 5-question /say trivia quiz (simplified from the live 3-minute timer).
# Answer activities are quest-driven: this script calls UpdateTaskActivity on
# each correct answer; the rank is granted by EVENT_TASK_COMPLETE ->
# plugin::BlessingGrantRank (single-authority design).
#
# Quiz state lives in character buckets, not entity variables. Buckets follow
# the character through zoning, relogging and zone-process recycles, where
# entity variables die; losing the index used to leave task 700235 active with
# no question to answer and every reply ignored. A missing or implausible index
# on hail now rebuilds the quiz instead: activities already credited stay
# credited (UpdateTaskActivity clamps at the goal count), so the run completes
# only what is still missing.

my $TREE = 216;
my $TASK = 700235;

# [question, [accepted answers]] -- classic-era lore, lowercase compare.
my @QUIZ = (
    ["Tassel's Tavern pours ale in which seaside city?", ['freeport']],
    ["McQuaids Dark Stout flows in which frozen city?", ['halas']],
    ["Deathsteel Ore is drawn from the earth of which continent?", ['kunark']],
    ["The heretic Erudites raised which city of night?", ['paineel']],
    ["The Fool's Gold tavern pours ale in which small town?", ['rivervale']],
    ["In which treetop city is the Sparkling Glass shop found?", ['kelethin']],
    ["How many portal stones ring the Plane of Knowledge?", ['24', 'twenty four', 'twenty-four']],
    ["Who rules the cat-city of Shar Vahl as king?", ['raja kerrath', 'raja']],
    ["What is the name of the great ship moored in the Abysmal Sea?", ['queen of thorns', 'the queen of thorns']],
    ["What number marks the miners guild of Kaladim?", ['628', 'six hundred twenty eight', 'six hundred and twenty eight']],
    ["Saryrn's raven is called what name?", ['sorrowsong']],
    ["Which dragon guards the lava pits of Veeshan's Peak?", ['hoshkar']],
);

sub _bless_lc {
    my $s = lc(shift // '');
    $s =~ s/[^a-z0-9 ]//g;
    $s =~ s/^\s+|\s+$//g;
    return $s;
}

# The shuffled question order, or an empty list when the stored state is not a
# usable five-question run. A lost bucket is the failure this guards against; a
# corrupt one would otherwise index past the pool.
sub _bless_picks {
    my ($client) = @_;
    my @picks = split /,/, ($client->GetBucket('blessquiz-q') || '');
    return () if @picks < 5;
    for my $p (@picks) {
        return () unless $p =~ /^\d+$/ && $p <= $#QUIZ;
    }
    return @picks;
}

sub _bless_clear {
    my ($client) = @_;
    $client->DeleteBucket('blessquiz-q');
    $client->DeleteBucket('blessquiz-idx');
}

sub _bless_ask {
    my ($client, $idx) = @_;
    my @picks = _bless_picks($client);
    return unless @picks && $idx >= 1 && $idx <= 5;
    plugin::Whisper("Question $idx of 5: " . $QUIZ[$picks[$idx - 1]][0]);
}

sub _bless_start {
    my ($client) = @_;
    my @order = (0 .. $#QUIZ);
    for my $i (reverse 1 .. $#order) {
        my $j = int(rand($i + 1));
        @order[$i, $j] = @order[$j, $i];
    }
    $client->SetBucket('blessquiz-q', join(',', @order));
    $client->SetBucket('blessquiz-idx', 1);
    _bless_ask($client, 1);
}

# Answerable question number for an active task, else 0.
sub _bless_index {
    my ($client) = @_;
    my $idx = int($client->GetBucket('blessquiz-idx') || 0);
    return 0 unless $idx >= 1 && $idx <= 5;
    return 0 unless _bless_picks($client);
    return $idx;
}

# An active task with activities still owed and no question to answer: the
# quiz can be rebuilt. A finished quiz is never restarted.
sub _bless_restartable {
    my ($client) = @_;
    return 0 unless $client->IsTaskActive($TASK);
    for my $i (1 .. 5) {
        return 1 if $client->GetTaskActivityDoneCount($TASK, $i) < 1;
    }
    return 0;
}

sub EVENT_SAY {
    my $deity  = plugin::BlessingCheckDeity($client);
    my $rank   = plugin::BlessingRank($client);
    my $answer = _bless_lc($text);

    my $active = $client->IsTaskActive($TASK);
    my $idx    = $active ? _bless_index($client) : 0;

    # mid-quiz: an answer is expected
    if ($idx && $answer ne 'hail') {
        my @picks = _bless_picks($client);
        my $ok = 0;
        for my $a (@{ $QUIZ[$picks[$idx - 1]][1] }) {
            $ok = 1 if $answer eq _bless_lc($a);
        }
        if ($ok) {
            $client->UpdateTaskActivity($TASK, $idx, 1);
            if ($idx >= 5) {
                _bless_clear($client);
                plugin::Whisper("The crystals chime as one. You did well to answer my questions, $name.");
            } else {
                $client->SetBucket('blessquiz-idx', $idx + 1);
                plugin::Whisper("The crystal glows brighter.");
                _bless_ask($client, $idx + 1);
            }
        } else {
            plugin::Whisper("The crystals dim. Think again, $name.");
        }
        return;
    }

    return unless $text =~ /hail/i;

    if ($rank < 1) {
        plugin::Whisper("First kindle your devotion at the Keeper of Devotion in The Bazaar, $name.");
    } elsif ($rank >= 2) {
        plugin::Whisper("You have already proven your memory, $name. The Wyrmqueen is content.");
    } elsif (!(plugin::BlessingIsAgnostic($deity) || $deity == $TREE)) {
        plugin::Whisper("The god I serve is not the god that binds you, $name.");
    } elsif (plugin::BlessingAssignRank2($client, $TREE)) {
        plugin::Whisper("So be it. Answer five questions of memory within the crystal -- say your answers aloud.");
        _bless_start($client);
    } elsif ($idx) {
        plugin::Whisper("Your task is already upon you, $name. Answer the question posed to you.");
        _bless_ask($client, $idx);
    } elsif (_bless_restartable($client)) {
        plugin::Whisper("The crystal has lost the thread of your answers, $name. Let us begin again.");
        _bless_start($client);
    } elsif (!$active && $client->IsTaskCompleted($TASK)) {
        plugin::Whisper("You have already given me your answers, $name. The Wyrmqueen's favor is yours.");
    } else {
        plugin::Whisper("Your task is already upon you, $name. Answer the question posed to you.");
    }
}
