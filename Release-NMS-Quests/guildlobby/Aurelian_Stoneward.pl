# Aurelian Stoneward - Era Completion & Charm Upgrade (Guild Lobby)
# Adapted for Triptych/EQS from Ascendant-Server
#   (server/quests/guildlobby/Aurelian_Stoneward.pl)
#
# 11 ages, Classic -> Underfoot:
#   1 Classic              2 Kunark               3 Velious
#   4 Luclin               5 Planes of Power
#   6 Gates of Discord + Lost Dungeons
#   7 Omens of War + Dragons of Norrath
#   8 Depths of Darkhollow + Prophecy of Ro
#   9 The Serpent's Spine + The Buried Sea
#  10 Secrets of Faydwer + Seeds of Destruction
#  11 Underfoot
#
# Charm items:
#   121850 121851 121852 121853 121854 (1-5)
#   121878 121879 121880 121881 121882 121883 (6-11)
#
# Gating uses the specific kill flags, not the stage name alone. The stage
# model is offset (a stage's prereqs are the previous era's capstones), and
# after PoP it is not one-expansion-per-stage. The top of the ladder follows
# the current model:
#   UF     = Lord Brekt, Rider of Discord (Korafax)  -> opens Underfoot
#   PostUF = The First Creation (Convorteum)         -> completes Underfoot
#
# Titles: 398/399/400 Classic, 401/402 Kunark, 411 Velious, 419 Luclin,
# 421 PoP, 422-433 the new ages.

use strict;
use warnings;

our ($client, $npc, $text, %itemcount, $popupid);

my @AGES = (
    {
        key        => 'classic',
        name       => 'Classic',
        item       => 121850,
        item_name  => 'Charm of the First Age',
        next       => 121851,
        grant_item => 1,
        checks     => [ ['RoK','lord nagafen'], ['RoK','lady vox'] ],
        kills      => [ "Lord Nagafen (Solusek's Eye)", 'Lady Vox (Permafrost)' ],
        titles     => [398, 399, 400],
        popup      => [5001, 5002],
        aliases    => [qw(classic oldworld)],
    },
    {
        key        => 'kunark',
        name       => 'Kunark',
        item       => 121851,
        item_name  => 'Charm of the Second Age',
        next       => 121852,
        checks     => [ ['SoV','talendor'], ['SoV','severilous'], ['SoV','trakanon'], ['SoV','gorenaire'] ],
        kills      => [ 'Talendor', 'Severilous', 'Trakanon', 'Gorenaire' ],
        titles     => [401, 402],
        popup      => [5003, 5004],
        aliases    => [qw(kunark rok)],
    },
    {
        key        => 'velious',
        name       => 'Velious',
        item       => 121852,
        item_name  => 'Charm of the Third Age',
        next       => 121853,
        checks     => [ ['SoL','wuoshi'], ['SoL','kelorek`dar'], ['SoL','klandicar'], ['SoL','zlandicar'], ['SoL','dozekar the cursed'] ],
        kills      => [ 'Wuoshi', 'Kelorek`Dar', 'Klandicar', 'Zlandicar', 'Dozekar the Cursed' ],
        titles     => [411],
        popup      => [5005, 5006],
        aliases    => [qw(velious sov)],
    },
    {
        key        => 'luclin',
        name       => 'Luclin',
        item       => 121853,
        item_name  => 'Charm of the Fourth Age',
        next       => 121854,
        checks     => [ ['PoP','grieg veneficus'], ['PoP','thought horror overfiend'], ['PoP','the insanity crawler'], ['PoP','xerkizh the creator'], ['PoP','emperor ssraeshza'] ],
        kills      => [ 'Grieg Veneficus', 'Thought Horror Overfiend', 'The Insanity Crawler', 'Xerkizh the Creator', 'Emperor Ssraeshza' ],
        titles     => [419],
        popup      => [5007, 5008],
        aliases    => [qw(luclin sol)],
    },
    {
        key        => 'pop',
        name       => 'Planes of Power',
        item       => 121854,
        item_name  => 'Charm of the Fifth Age',
        next       => 121878,
        checks     => [ ['DoN','xegony'], ['DoN','fennin ro the tyrant of fire'], ['DoN','coirnav the avatar of water'], ['DoN','rathe council'], ['DoN','agnarr the storm lord'] ],
        kills      => [ 'Xegony', 'Fennin Ro', 'Coirnav', 'Rathe Council', 'Agnarr the Storm Lord' ],
        titles     => [421],
        popup      => [5009, 5010],
        aliases    => [qw(pop planes)],
    },
    {
        key        => 'god_ldon',
        name       => 'Gates of Discord & Lost Dungeons',
        item       => 121878,
        item_name  => 'Charm of the Sixth Age',
        next       => 121879,
        checks     => [ ['OoW','tunat`muram cuu vauax'], ['DoD','warlord imal ojun'] ],
        kills      => [ 'Tunat`Muram Cuu Vauax (Tacvi)', 'Warlord Imal Ojun (Rujarkian Hills)' ],
        titles     => [422, 423],
        popup      => [5021, 5022],
        aliases    => [qw(god ldon gates lost)],
    },
    {
        key        => 'oow_don',
        name       => 'Omens of War & Dragons of Norrath',
        item       => 121879,
        item_name  => 'Charm of the Seventh Age',
        next       => 121880,
        checks     => [ ['PoR','anguish'], ['PoR','vishimtar the fallen'] ],
        kills      => [ 'Overlord Mata Muram (Anguish)', 'Vishimtar the Fallen (The Nest)' ],
        titles     => [424, 425],
        popup      => [5023, 5024],
        aliases    => [qw(oow omens dragons)],
    },
    {
        key        => 'dod_por',
        name       => 'Depths of Darkhollow & Prophecy of Ro',
        item       => 121880,
        item_name  => 'Charm of the Eighth Age',
        next       => 121881,
        checks     => [ ['PoR','mayong mistmoore dreadspire'] ],
        custom     => sub {
            my $c = shift;
            return 0 unless (($c->GetBucket('por.daosheen') || 0) == 1);
            return 0 unless (($c->GetBucket('por.sullon')   || 0) == 1);
            return 0 unless (($c->GetBucket('por.suchun')   || 0) == 1);
            return 1;
        },
        kills      => [ 'Mayong Mistmoore (Demi-Plane)', 'Daosheen the Firstborn (Skylance)', 'Sullon Zek (Razorthorn)', 'Suchun, Blood Warden (Takish-Hiz)' ],
        titles     => [426, 427],
        popup      => [5025, 5026],
        aliases    => [qw(dod por darkhollow prophecy)],
    },
    {
        key        => 'tss_tbs',
        name       => "The Serpent's Spine & The Buried Sea",
        item       => 121881,
        item_name  => 'Charm of the Ninth Age',
        next       => 121882,
        checks     => [ ['TSS','deathknell'], ['TBS','dyn`leth'], ['SoF','solusek ro'], ['SoF','mayong mistmoore'] ],
        kills      => [ 'Ayonae Ro (Deathknell)', 'Dyn`Leth (Ashengate)', 'Solusek Ro (Solteris)', 'Mayong Mistmoore (Solteris)' ],
        titles     => [428, 429],
        popup      => [5027, 5028],
        aliases    => [qw(tss tbs serpent spine buried)],
    },
    {
        key        => 'sof_sod',
        name       => 'Secrets of Faydwer & Seeds of Destruction',
        item       => 121882,
        item_name  => 'Charm of the Tenth Age',
        next       => 121883,
        checks     => [ ['SoD','kerafyrm-crystallos'], ['UF','lord brekt'] ],
        kills      => [ 'Kerafyrm (Crystallos)', 'Lord Brekt, Rider of Discord (Korafax)' ],
        titles     => [430, 431],
        popup      => [5029, 5030],
        aliases    => [qw(sof sod faydwer seeds)],
    },
    {
        key        => 'uf',
        name       => 'Underfoot',
        item       => 121883,
        item_name  => 'Charm of the Eleventh Age',
        next       => undef,
        checks     => [ ['PostUF','the first creation'] ],
        kills      => [ 'The First Creation (Convorteum)' ],
        titles     => [432, 433],
        popup      => [5031, 5032],
        aliases    => [qw(uf underfoot)],
    },
);

sub era_complete {
    my ($age) = @_;
    foreach my $check (@{$age->{checks}}) {
        my ($stage, $objective) = @$check;
        return 0 unless plugin::GetSubflag($client, $stage, $objective);
    }
    if ($age->{custom}) {
        return 0 unless $age->{custom}->($client);
    }
    return 1;
}

sub awarded {
    my ($key) = @_;
    return quest::get_data($key . '_' . $client->CharacterID());
}

sub era_status_line {
    my ($done) = @_;
    return $done ? "<c \"#00FF00\">DEFEATED</c>" : "<c \"#FF0000\">Not Defeated</c>";
}

sub handle_age {
    my ($age) = @_;
    my $aname    = $age->{name};
    my $iname    = $age->{item_name};
    my $complete = era_complete($age);
    my $already  = awarded($age->{key} . '_awarded');

    my $body = '<c "#FFD700"><b>' . $aname . ' Era Completion Status</b></c><br><br>'
             . '<c "#FFFFFF">To complete the ' . $aname . ' era, you must defeat:</c><br><br>'
             . join('<br>', map { '<c "#00FFFF">' . $_ . '</c>' } @{$age->{kills}})
             . '<br><br><c "#FFFFFF">Era status:</c> ' . era_status_line($complete) . '<br><br>';

    if ($already) {
        $client->Popup2($aname . ' Era Status',
            $body . '<c "#FFFFFF">You have already claimed your ' . $aname . ' rewards on this character!</c>',
            0, 0, 0, 0);
        return;
    }

    if ($complete) {
        my ($next_age) = $age->{next} ? grep { $_->{item} == $age->{next} } @AGES : ();
        my $n = scalar @{$age->{titles}};
        my $reward = '&bull; ' . $n . ' new title' . ($n == 1 ? '' : 's');
        if ($age->{grant_item}) {
            $reward = '&bull; ' . $iname . '<br>' . $reward;
        }
        if ($next_age) {
            $reward .= '<br><br><c "#FFAA00">After claiming, hand me your ' . $iname
                     . ' to upgrade it to the ' . $next_age->{item_name} . '!</c>';
        }
        $client->Popup2($aname . ' Era Completion',
            $body . '<c "#FFD700">Rewards:</c><br>' . $reward
                  . '<br><br><c "#FFFFFF">Click OK to claim your rewards!</c>',
            $age->{popup}[0], $age->{popup}[1], 2, 0, 'Claim Rewards', 'Cancel');
        return;
    }

    $client->Popup2($aname . ' Era Completion',
        $body . '<c "#FF9900">You must defeat all of the ' . $aname
              . ' bosses to complete this era.</c><br>Return to me when you have accomplished this feat!',
        0, 0, 0, 0);
}

sub claim_age {
    my ($age) = @_;
    my $aname = $age->{name};
    my $iname = $age->{item_name};
    my $key   = $age->{key} . '_awarded';

    if (awarded($key)) {
        plugin::Whisper('You have already claimed your ' . $aname . ' rewards!');
        return;
    }
    unless (era_complete($age)) {
        plugin::Whisper('I cannot grant you the rewards. You have not completed the ' . $aname . ' era.');
        return;
    }
    unless (quest::getitemstat($age->{item}, 'id')) {
        plugin::Whisper('The ' . $iname . ' is not loaded in the world item data. An administrator must rebuild shared memory (#hotfix items). Your claim was NOT recorded.');
        return;
    }

    if ($age->{grant_item}) {
        $client->SummonItem($age->{item});
    }
    foreach my $t (@{$age->{titles}}) {
        quest::enabletitle($t);
    }
    quest::set_data($key . '_' . $client->CharacterID(), $client->GetCleanName());
    $client->NotifyNewTitlesAvailable();

    my $n = scalar @{$age->{titles}};
    my $title_msg = $n . ' new title' . ($n == 1 ? '' : 's');
    if ($age->{grant_item}) {
        $client->Message(15, 'You received the ' . $iname . ' and unlocked ' . $title_msg . '!');
    } else {
        $client->Message(15, 'You unlocked ' . $title_msg . '! Hand Aurelian your previous charm to upgrade it to the ' . $iname . '.');
    }
    plugin::Whisper('Congratulations, ' . $client->GetCleanName() . '! Your ' . $aname . ' achievements have been rewarded.');
    quest::we(15, $client->GetCleanName() . ' has completed the ' . $aname . ' era! Congratulations, champion!');
}

sub EVENT_SAY {
    my $name = $client->GetCleanName();

    if ($text =~ /hail/i) {
        my @links = map { quest::saylink($_->{key}, 1, $_->{name}) } @AGES;
        plugin::Whisper('Greetings, ' . $name . '. I am Aurelian Stoneward, keeper of legendary achievements.');
        plugin::Whisper('I can help you claim rewards for completing: ' . join(' | ', @links[0 .. 5]) . '.');
        plugin::Whisper('... ' . join(' | ', @links[6 .. $#links]) . '.');
        foreach my $age (@AGES) {
            if (era_complete($age) && !awarded($age->{key} . '_awarded')) {
                plugin::Whisper('I see you have completed the ' . $age->{name} . ' era! You have rewards waiting.');
            }
        }
        return;
    }

    my $matched;
    foreach my $age (@AGES) {
        my $key = $age->{key};
        if ($text =~ /\b\Q$key\E\b/i) {
            $matched = $age;
            last;
        }
    }
    if (!$matched) {
        foreach my $age (@AGES) {
            foreach my $alias (@{$age->{aliases} || []}) {
                if ($text =~ /\b\Q$alias\E\b/i) {
                    $matched = $age;
                    last;
                }
            }
            last if $matched;
        }
    }
    if ($matched) {
        handle_age($matched);
    }
}

sub EVENT_POPUPRESPONSE {
    my ($claim) = grep { $_->{popup}[0] == $popupid } @AGES;
    if ($claim) {
        claim_age($claim);
        return;
    }
    my ($cancel) = grep { $_->{popup}[1] == $popupid } @AGES;
    if ($cancel) {
        plugin::Whisper('Very well. Return when you are ready to claim your rewards.');
    }
}

sub EVENT_ITEM {
    my @CHARM_IDS = map { $_->{item} } @AGES;

    # Reject charm turn-ins that still have augments installed.
    for my $slot (1 .. 4) {
        my $inst = plugin::val("item${slot}_inst");
        next unless $inst;
        my $traded_id = plugin::val("item${slot}");
        next unless $traded_id && grep { $_ == $traded_id } @CHARM_IDS;
        for my $aug (0 .. 5) {
            my $aug_id = $inst->GetAugmentItemID($aug);
            if ($aug_id && $aug_id > 0) {
                plugin::Whisper('I cannot accept a charm that has augments in it! Please remove all augments before handing me the charm.');
                plugin::return_items(\%itemcount);
                return;
            }
        }
    }

    my ($source_age) = grep { $itemcount{$_->{item}} } @AGES;
    unless ($source_age) {
        plugin::return_items(\%itemcount);
        return;
    }

    my ($next_age) = $source_age->{next} ? grep { $_->{item} == $source_age->{next} } @AGES : ();
    unless ($next_age) {
        plugin::Whisper('That charm is already the final age.');
        plugin::return_items(\%itemcount);
        return;
    }

    unless (awarded($next_age->{key} . '_awarded')) {
        plugin::Whisper('You have not yet claimed the ' . $next_age->{name} . ' era rewards. Please click "Claim Rewards" in my menu first, then hand me the charm.');
        plugin::return_items(\%itemcount);
        return;
    }

    unless (quest::getitemstat($next_age->{item}, 'id')) {
        plugin::Whisper('The next charm is not loaded in the world item data. An administrator must rebuild shared memory (#hotfix items). Returning your charm.');
        plugin::return_items(\%itemcount);
        return;
    }

    unless (plugin::check_handin(\%itemcount, $source_age->{item} => 1)) {
        plugin::return_items(\%itemcount);
        return;
    }

    $client->SummonItem($next_age->{item});
    plugin::Whisper('Your charm has been upgraded! This enhanced ' . $next_age->{item_name} . ' reflects your mastery over the ' . $next_age->{name} . ' era.');
    $client->Message(15, 'You received: ' . $next_age->{item_name});
}

1;
