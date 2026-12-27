# Breakpoints for original flagging system:
# Kunark: 2
# Velious: 3
# Luclin: 14
# Planes of Power: 19
# 'Fabled Classic'/Quarm-Kill: 20

#Some Constants
my $BERSERKER = 16;
my $BEASTLORD = 15;
my $IKSAR     = 128;
my $VAH_SHIR  = 130;
my $DRAKKIN   = 522;
my $GUKTAN    = 330;

my %atlas = (
#    'cabeast'        => 'RoK',
#    'cabwest'        => 'RoK',
    'burningwood'    => 'RoK',
    'dreadlands'     => 'RoK',
    'emeraldjungle'  => 'RoK',
#    'fieldofbone'    => 'RoK',
    'firiona'        => 'RoK',
    'overthere'      => 'RoK',
    'frontiermtns'   => 'RoK',
#    'lakeofillomen'  => 'RoK',
#    'swampofnohope'  => 'RoK',
    'timorous'       => 'RoK',
    'trakanon'       => 'RoK',
#    'warslikswood'   => 'RoK',
    'chardok'        => 'RoK',
    'citymist'       => 'RoK',
    'dalnir'         => 'RoK',
    'charasis'       => 'RoK',
    'kaesora'        => 'RoK',
#    'kurn'           => 'RoK',
    'nurga'          => 'RoK',
    'droga'          => 'RoK',
    'sebilis'        => 'RoK',
    'skyfire'        => 'RoK',
    'veksar'         => 'RoK', # Out of Era
    'chardokb'       => 'RoK', # Out of Era
    'veeshan'        => 'RoK', # Out of Era
    'cobaltscar'     => 'SoV',
    'crystal'        => 'SoV',
    'necropolis'     => 'SoV',
    'eastwastes'     => 'SoV',
    'greatdivide'    => 'SoV',
    'iceclad'        => 'SoV',
    'kael'           => 'SoV',
    'sleeper'        => 'SoV',
    'growthplane'    => 'SoV',
    'sirens'         => 'SoV',
    'templeveeshan'  => 'SoV',
    'thurgadina'     => 'SoV',
    'thurgadinb'     => 'SoV',
    'frozenshadow'   => 'SoV',
    'wakening'       => 'SoV',
    'westwastes'     => 'SoV',
    'velketor'       => 'SoV',
    'skyshrine'      => 'SoV',
    'eastwastes'     => 'SoV',
    'stonebrunt'     => 'RoK',    
    'gunthak'        => 'RoK',
    'nadox'          => 'RoK',
    'dulak'          => 'RoK',
    'hatesfury'      => 'RoK',
    'torgiran'       => 'RoK',
    'mischiefplane'  => 'SoV',
    'guke'           => 'LDoN',
    'gukg'           => 'LDoN',
    'rujd'           => 'LDoN',
    'rujg'           => 'LDoN',
    'takc'           => 'LDoN',
    'mmcc'           => 'LDoN',
    'mirb'           => 'LDoN',
    'grimling'       => 'SoL',
    'acrylia'        => 'SoL',
    'akheva'         => 'SoL',
    'dawnshroud'     => 'SoL',
    'echo'           => 'SoL',
    'fungusgrove'    => 'SoL',
    'griegsend'      => 'SoL',
#    'hollowshade'    => 'SoL',
    'netherbian'     => 'SoL',
#    'paludal'        => 'SoL',
    'sseru'          => 'SoL',
    'scarlet'        => 'SoL',
#    'shadeweaver'    => 'SoL',
    'shadowhaven'    => 'SoL',
#    'sharvahl'       => 'SoL',
    'ssratemple'     => 'SoL',
    'katta'          => 'SoL',
    'mseru'          => 'SoL',
    'thedeep'        => 'SoL',
    'thegrey'        => 'SoL',
    'tenebrous'      => 'SoL',
    'twilight'       => 'SoL',
    'umbral'         => 'SoL',
    'vexthal'        => 'SoL',
    'nexus'          => 'SoL',
    'jaggedpine'     => 'RoK',    
    'soldungc'       => 'PoP', # Out of Era
    'poknowledge'    => 'PoP',
    'potranquility'  => 'PoP',
    'ponightmare'    => 'PoP',
    'nightmareb'     => 'PoP',
    'podisease'      => 'PoP',
    'poinnovation'   => 'PoP',
    'pojustice'      => 'PoP',
    'postorms'       => 'PoP',
    'povalor'        => 'PoP',
    'potorment'      => 'PoP',
    'codecay'        => 'PoP',
    'hohonora'       => 'PoP',
    'hohonorb'       => 'PoP',
    'bothunder'      => 'PoP',
    'potactics'      => 'PoP',
    'solrotower'     => 'PoP',
    'pofire'         => 'PoP',
    'poair'          => 'PoP',
    'powater'        => 'PoP',
    'poeartha'       => 'PoP',
    'poearthb'       => 'PoP',
    'potimea'        => 'PoP',
    'potimeb'        => 'PoP',
    'powar'          => 'PoP', # Plane of War, PoP-ized (Bonzz pow.htm port)

    'barindu'        => 'GoD',
    'ferubi'         => 'GoD',
    'ikkinz'         => 'GoD',
    'kodtaz'         => 'GoD',
    'natimbi'        => 'GoD',
    'qinimi'         => 'GoD',
    'qvic'           => 'GoD',
    'riwwi'          => 'GoD',
    'snlair'         => 'GoD',
    'snpool'         => 'GoD',
    'snplant'        => 'GoD',
    'sncrematory'    => 'GoD',
    'tacvi'          => 'GoD',
    'tipt'           => 'GoD',
    'txevu'          => 'GoD',
    'uqua'           => 'GoD',
    'vxed'           => 'GoD',
    'yxtta'          => 'GoD',
    'nedaria'        => 'GoD',

    'anguish'        => 'OoW',
    'harbingers'     => 'OoW',
    'provinggrounds' => 'OoW',
    'causeway'       => 'OoW',
    'dranik'         => 'OoW',
    'draniksscar'    => 'OoW',
  'dranikcatacombsa' => 'OoW',
  'dranikcatacombsb' => 'OoW',
  'dranikcatacombsc' => 'OoW',
    'dranikhollowsa' => 'OoW',
    'dranikhollowsb' => 'OoW',
    'dranikhollowsc' => 'OoW',
    'draniksewersa'  => 'OoW',
    'draniksewersb'  => 'OoW',
    'draniksewersc'  => 'OoW',
    'riftseekers'    => 'OoW',
    'bloodfields'    => 'OoW',
    'wallofslaughter'=> 'OoW',

    'thenest'        => 'DoN',
    'delvea'         => 'DoN',
    'stillmoona'     => 'DoN',
    'stillmoonb'     => 'DoN',
    'broodlands'     => 'DoN',
    'thundercrest'   => 'DoN',
    'delveb'         => 'DoN',

    'illsalin'       => 'DoD',
    'illsalina'      => 'DoD',
    'illsalinb'      => 'DoD',
    'illsalinc'      => 'DoD',
    'dreadspire'     => 'DoD',
    'drachnidhive'   => 'DoD',
    'drachnidhivea'  => 'DoD',
    'drachnidhiveb'  => 'DoD',
    'drachnidhivec'  => 'DoD',
    'westkorlach'    => 'DoD',
    'westkorlacha'   => 'DoD',
    'westkorlachb'   => 'DoD',
    'westkorlachc'   => 'DoD',
    'eastkorlach'    => 'DoD',
    'eastkorlacha'   => 'DoD',
    'shadowspine'    => 'DoD',
    'corathus'       => 'DoD',
    'corathusa'      => 'DoD',
    'corathusb'      => 'DoD',
    'nektulosa'      => 'DoD',

    'arcstone'       => 'PoR',
    'relic'          => 'PoR',
    'skylance'       => 'PoR',
    'devastation'    => 'PoR',
    'devastationa'   => 'PoR',
    'rage'           => 'PoR',
    'ragea'          => 'PoR',
    'takishruins'    => 'PoR',
    'takishruinsa'   => 'PoR',
    'elddar'         => 'PoR',
    'elddara'        => 'PoR',
    'theater'        => 'PoR',
    'theatera'       => 'PoR',

    'crescent'       => 'TSS',
    'moors'          => 'TSS',
    'stonehive'      => 'TSS',
    'mesa'           => 'TSS',
    'roost'          => 'TSS',
    'steppes'        => 'TSS',
    'icefall'        => 'TSS',
    'valdeholm'      => 'TSS',
    'frostcrypt'     => 'TSS',
    'sunderock'      => 'TSS',
    'vergalid'       => 'TSS',
    'direwind'       => 'TSS',
    'ashengate'      => 'TSS',

    'kattacastrum'   => 'TBS',
    'thalassius'     => 'TBS',
    'zhisza'         => 'TBS',
    'silyssar'       => 'TBS',
    'solteris'       => 'TBS',
    'barren'         => 'TBS',
    'buriedsea'      => 'TBS',
    'jardelshook'    => 'TBS',
    'monkeyrock'     => 'TBS',
    'suncrest'       => 'TBS',
    'deadbone'       => 'TBS',
    'blacksail'      => 'TBS',
    'maidensgrave'   => 'TBS',
    'redfeather'     => 'TBS',
    'shipmvp'        => 'TBS',
    'shipmvu'        => 'TBS',
    'shippvu'        => 'TBS',
    'shipuvu'        => 'TBS',
    'shipmvm'        => 'TBS',

    'mechanotus'     => 'SoF',
    'mansion'        => 'SoF',
    'steamfactory'   => 'SoF',
    'shipworkshop'   => 'SoF',
    'gyrospireb'     => 'SoF',
    'gyrospirez'     => 'SoF',
    'dragonscale'    => 'SoF',
    'lopingplains'   => 'SoF',
    'hillsofshade'   => 'SoF',
    'bloodmoon'      => 'SoF',
    'crystallos'     => 'SoF',
    'guardian'       => 'SoF',
    'cryptofshade'   => 'SoF',
    'dragonscaleb'   => 'SoF',

    'atiiki'         => 'TBS',

    # Seeds of Destruction
    'bertoxtemple'   => 'SoD',
    'discord'        => 'SoD',
    'discordtower'   => 'SoD',
    'korascian'      => 'SoD',
    'oceangreenhills' => 'SoD',
    'oceangreenvillage' => 'SoD',
    'oldblackburrow' => 'SoD',
    'oldbloodfield'  => 'SoD',
    'oldcommons'     => 'SoD',
    'olddranik'      => 'SoD',
    'oldfieldofbone' => 'SoD',
    'oldhighpass'    => 'SoD',
    'oldkaesoraa'    => 'SoD',
    'oldkaesorab'    => 'SoD',
    'oldkithicor'    => 'SoD',
    'oldkurn'        => 'SoD',
    'precipiceofwar' => 'SoD',
    'rathechamber'   => 'SoD',
    'thevoida'       => 'SoD',
    'thevoidb'       => 'SoD',
    'thevoidc'       => 'SoD',
    'thevoidd'       => 'SoD',
    'thevoide'       => 'SoD',
    'thevoidf'       => 'SoD',
    'thevoidg'       => 'SoD',
    'toskirakk'      => 'SoD',

    # Underfoot (expansion 16). The era opens when Lord Brekt falls in
    # Korafax (stage UF); the Convorteum is Underfoot content, not SoD.
    'arthicrex'      => 'UF',
    'brellsarena'    => 'UF',
    'brellsrest'     => 'UF',
    'brellstemple'   => 'UF',
    'convorteum'     => 'UF',
    'coolingchamber' => 'UF',
    'dragoncrypt'    => 'UF',
    'foundation'     => 'UF',
    'fungalforest'   => 'UF',
    'lichencreep'    => 'UF',
    'pellucid'       => 'UF',
    'shiningcity'    => 'UF',
    'stonesnake'     => 'UF',
    'underquarry'    => 'UF',

    # Post-Underfoot content shares the PostUF gate until it is split into
    # custom content; the First Creation opens it.
    # Deliberately NOT gated: weddingchapel/weddingchapeldark (event zones),
    # neighborhood/house interiors (player housing), and the exp-99
    # system/misc zones (tutorial, load, clz, arttest, ...).
    'alkabormare'    => 'PostUF',
    'fallen'         => 'PostUF',
    'feerrott2'      => 'PostUF',
    'housegarden'    => 'PostUF',
    'miragulmare'    => 'PostUF',
    'morellcastle'   => 'PostUF',
    'somnium'        => 'PostUF',
    'thuledream'     => 'PostUF',
    'thulehouse1'    => 'PostUF',
    'thulehouse2'    => 'PostUF',
    'thulelibrary'   => 'PostUF',
    'well'           => 'PostUF',
    'arelis'         => 'PostUF',
    'argath'         => 'PostUF',
    'beastdomain'    => 'PostUF',
    'cityofbronze'   => 'PostUF',
    'eastsepulcher'  => 'PostUF',
    'pillarsalra'    => 'PostUF',
    'resplendent'    => 'PostUF',
    'rubak'          => 'PostUF',
    'sarithcity'     => 'PostUF',
    'sepulcher'      => 'PostUF',
    'westsepulcher'  => 'PostUF',
    'windsong'       => 'PostUF',
    'breedinggrounds' => 'PostUF',
    'chapterhouse'   => 'PostUF',
    'crystalshard'   => 'PostUF',
    'eastwastesshard' => 'PostUF',
    'eviltree'       => 'PostUF',
    'grelleth'       => 'PostUF',
    'kaelshard'      => 'PostUF',
    'shardslanding'  => 'PostUF',
    'xorbb'          => 'PostUF',
);

# Global hash of valid stages
my @STAGES = qw(RoK SoV SoL PoP GoD OoW DoN LDoN DoD PoR TSS TBS SoF SoD FNagafen UF PostUF);
my %VALID_STAGES = map { $_ => 1 } @STAGES;

# Stages open on NMS (multiclass) servers. Anything not listed here is time-locked
# regardless of kill flags; unlocking a new expansion is a one-line change here.
# Stages listed here still require their kill prerequisites (see %STAGE_PREREQUISITES)
# to be earned per-account before the stage's zones are eligible.
my %NMS_UNLOCKED_STAGES = map { $_ => 1 } qw(RoK SoV SoL PoP GoD OoW DoN LDoN DoD PoR TSS TBS SoF SoD FNagafen UF PostUF);

# Global hash of stage prerequisites
my %STAGE_PREREQUISITES = (
    'RoK' => ['Lord Nagafen', 'Lady Vox'],
    'SoV' => ['Trakanon', 'Gorenaire', 'Severilous', 'Talendor'],
    'SoL' => ['Klandicar', 'Zlandicar', 'Wuoshi', 'Dozekar the Cursed', 'Kelorek`Dar'],
    'PoP' => ['Thought Horror Overfiend', 'The Insanity Crawler', 'Grieg Veneficus', 'Xerkizh the Creator', 'Emperor Ssraeshza'],
    'GoD' => ['Saryrn'],
    'OoW' => ['Tunat`Muram Cuu Vauax'],   # final boss of Tacvi (GoD); flag NPC is spawned by tacvi/encounters/tmcv.lua
    'DoN' => ['Xegony', 'Fennin Ro the Tyrant of Fire', 'Coirnav the Avatar of Water', 'Rathe Council', 'Agnarr the Storm Lord'],
    'DoD' => ['Tunat`Muram Cuu Vauax', 'Warlord Imal Ojun'],   # Depths of Darkhollow unlocks on the GoD end boss (same kill that opens OoW) + the LDoN Rujarkian Hills raid warlord
    'PoR' => ['Master of Hate', 'Master of Weaponry', 'Master of Foresight', 'Master of Specialization', 'Master of Adaptation', 'Master of Destruction', 'Anguish', 'Vishimtar the Fallen', 'Mayong Mistmoore Dreadspire'],   # all six MPG chamber Masters + Anguish (OMM) + the DoN Nest raid dragon + Demi-Plane Mayong (DoDH endboss)
    'TSS' => ['Deathknell'],              # Deathknell, Tower of Dissonance clear
    'TBS' => ['Dyn`Leth'],                # Ashengate Dyn'Leth raid
    'SoF' => ['Solusek Ro', 'Mayong Mistmoore'],   # the two gods in Solteris (TBS-era raid)
    'LDoN' => ['Xegony', 'Fennin Ro the Tyrant of Fire', 'Coirnav the Avatar of Water', 'Rathe Council', 'Agnarr the Storm Lord'],   # opens alongside DoN (same PoP elemental gods)
    'SoD' => ['Kerafyrm', 'Kerafyrm-Crystallos'],   # SoF-era capstone: the Sleeper in both Sleeper's Tomb and Crystallos
    'FNagafen' => ['Quarm'],
    'UF' => ['Lord Brekt'],           # SoD-era capstone: Lord Brekt, Rider of Discord (Korafax raid 4); his fall opens the Underfoot
    'PostUF' => ['The First Creation'],  # UF-era capstone: Convorteum seven-ward finale (Rasper miscRaidProg); opens the post-Underfoot custom gate
    # ... and so on for each stage
);

foreach my $key (keys %STAGE_PREREQUISITES) {
    @{$STAGE_PREREQUISITES{$key}} = map { lc } @{$STAGE_PREREQUISITES{$key}};
}

# Normalize the objectives to lowercase for case-insensitive handling
foreach my $stage (keys %STAGE_PREREQUISITES) {
    next if $STAGE_PREREQUISITES{$stage}[0] eq 'Disabled';  # Skip normalization if stage is disabled
    @{$STAGE_PREREQUISITES{$stage}} = map { lc } @{$STAGE_PREREQUISITES{$stage}};
}

my %STAGE_DESCRIPTIONS = (
    'RoK' => "Ruins of Kunark",
    'SoV' => "Scars of Velious",
    'SoL' => "Shadows of Luclin",
    'PoP' => "Planes of Power",
    'GoD' => "Gates of Discord",
    'OoW' => "Omens of War",
    'DoN' => "Dragons of Norrath",
    'LDoN' => "Lost Dungeons of Norrath",
    'DoD' => "Depths of Darkhollow",
    'PoR' => "Prophecy of Ro",
    'TSS' => "The Serpent's Spine",
    'TBS' => "The Buried Sea",
    'SoF' => "Secrets of Faydwer",
    'SoD' => "Seeds of Destruction",
    'FNagafen' => "Fabled Nagafen's Lair",
    'UF' => "Underfoot",
    'PostUF' => "Post-Underfoot",
);

# Convert to a direct lookup hash
our %DIRECT_LOOKUP;
foreach my $stage (keys %STAGE_PREREQUISITES) {
    foreach my $objective (@{$STAGE_PREREQUISITES{$stage}}) {
        $DIRECT_LOOKUP{$objective} = 1;
    }
}

sub list_unlock_progress {
    my $client = shift;
    foreach my $stage (@STAGES) {
        next unless exists $STAGE_DESCRIPTIONS{$stage};
        if (is_stage_complete($client, $stage)) {
            plugin::YellowText("You have unlocked access to $STAGE_DESCRIPTIONS{$stage}.");
        } else {
            plugin::YellowText("You have NOT unlocked access to $STAGE_DESCRIPTIONS{$stage}.");
        }
    }
}

sub list_stage_prereq {
    my ($client, $target_stage) = @_;

    if (exists $STAGE_PREREQUISITES{$target_stage}) {
        my $prereqs = $STAGE_PREREQUISITES{$target_stage};
        
        if ($prereqs && @$prereqs ne 'Disabled') {
            foreach my $objective (@$prereqs) {
                my $completed = GetSubflag($client, $target_stage, $objective) ? "Completed" : "Not Completed";
                $objective =~ s/\b(\w)/\U$1/g;
                plugin::YellowText("$objective: $completed");
            }
        }
    }
}

sub get_subflag_stage {
    my ($subflag_name) = @_;
    $subflag_name = lc($subflag_name);  # Normalize the subflag name

    foreach my $stage (keys %STAGE_PREREQUISITES) {
        if (grep { lc($_) eq $subflag_name } @{$STAGE_PREREQUISITES{$stage}}) {
            return $stage;  # Return the stage name if found
        }
    }
    return undef;  # Return undefined if the subflag name is not found in any stage
}

sub subflag_exists {
    my ($search_term) = @_;
    $search_term = lc($search_term);  # Normalize the search term
    return $DIRECT_LOOKUP{$search_term} // 0;  # Returns 1 if present, 0 otherwise
}

# Subroutine to find the next stage
sub get_next_stage {
    my ($current_stage) = @_;

    # Find the index of the current stage
    my ($index) = grep { $STAGES[$_] eq $current_stage } 0..$#STAGES;

    # If the current stage is not the last one, return the next stage
    if (defined $index && $index < $#STAGES) {
        return $STAGES[$index + 1];
    }

    # Return undefined if the current stage is the last one or not found
    return;
}

# Breakpoints for original flagging system:
# Kunark: 2
# Velious: 3
# Luclin: 14
# Planes of Power: 19
# 'Fabled Classic'/Quarm-Kill: 20

# The new data structure will be independent flag variables for each stage, ie AccountID-progress-flag-RoK
# This is stored as a serialized hash using plugin::SerializeHash and plugin::DeserializeHash
# set_subflag does all the heavy lifting of setting flags

sub GetSubflag {
    my ($client, $stage, $objective) = @_;
    $objective = lc($objective);  # Normalize the objective to lowercase

    my $progress_flag = GetProgressFlag($client, $stage);

    # Deserialize the flag into a hash
    my %original_flag = plugin::DeserializeHash($progress_flag);

    # Create a new hash with all keys normalized to lowercase
    my %normalized_flag;
    foreach my $key (keys %original_flag) {
        $normalized_flag{lc($key)} = $original_flag{$key};
    }

    # Return the value using the normalized objective key
    return $normalized_flag{$objective};
}

sub SetSubflag {
    my ($client, $stage, $objective, $value) = @_;
    $value //= 1;  # Default value is 1 if not otherwise defined
    $objective = lc($objective);  # Normalize the objective

    quest::debug($objective);

    # Check if the stage is valid
    return 0 unless exists $VALID_STAGES{$stage};

    quest::debug($objective);

    # Get the current progress flag using the new getter
    my $progress_flag = GetProgressFlag($client, $stage);

    # Deserialize the current account progress into a hash
    my %account_progress = plugin::DeserializeHash($progress_flag);

    # Capture the pre-update value: the milestone side effects below (cap raise,
    # waypoints, keyring, race/class locks) must fire exactly when the objective
    # actually changes, which cannot be tested after the hash is updated.
    my $objective_changed = (!exists $account_progress{$objective} || $account_progress{$objective} ne $value);

    # Update the progress for the specific objective
    $account_progress{$objective} = $value;

    # Set the updated flag using the new setter
    SetProgressFlag($client, $stage, plugin::SerializeHash(%account_progress));

    quest::debug("Check 3 : $stage - " . GetProgressFlag($client, $stage));

    if ($stage eq 'RoK') {
        plugin::BlueText("Your mind flashes with recollections of savage lands; dense jungles, desolate swamps, and fiery wastes.");
    }
    elsif ($stage eq 'SoV') {
        plugin::BlueText("You almost feel a chill in your bones as your mind fills with visions of endless ice plains, and fortresses filled with Giants and Dragons alike.");
    }
    elsif ($stage eq 'SoL') {
        plugin::BlueText("Your mind recoils at the eldritch horror; dark shadows whisper to you of rites and mysteries alike.");
    }
    elsif ($stage eq 'PoP') {
        plugin::BlueText("You sense a disturbance in the planes; a power grows near... again.");
    }
    elsif ($stage eq 'GoD') {
        plugin::BlueText("You remember an island lost to the mists, conquered and shattered, yet its people's will remains unbroken.");
    }
    elsif ($stage eq 'OoW') {
        plugin::BlueText("You recall the Overlord of the invasion, sitting in his throne as he surveys the worlds he regards as prey.");
    }
    elsif ($stage eq 'DoN') {
        plugin::BlueText("You recall the ancient dragons, and grow fearful at the prospect of them stirring once more.");
    }
    elsif ($stage eq 'LDoN') {
        plugin::BlueText("Dungeons older than memory shift beneath the surface; the lost places of Norrath open their doors.");
    }
    elsif ($stage eq 'DoD') {
        plugin::BlueText("The dark hollow echoes with the skittering of the forgotten; the priestess waits beneath the reef.");
    }
    elsif ($stage eq 'PoR') {
        plugin::BlueText("You feel the radiance of the Burning Prince upon your brow, and the ruins of a fallen empire call to you.");
    }
    elsif ($stage eq 'TSS') {
        plugin::BlueText("The bones of the mountains stir; the Circle of the Crystalwing watches over their chosen.");
    }
    elsif ($stage eq 'TBS') {
        plugin::BlueText("The tide rises to swallow the shore, and the depths churn with the fury of Ro.");
    }
    elsif ($stage eq 'SoF') {
        plugin::BlueText("The gears of Mechanotus turn, and the sleeping wyrm beneath Crystallos stirs in its dreaming.");
    }
    elsif ($stage eq 'SoD') {
        plugin::BlueText("The discord stirs; armies muster for a war that rages across the ashes of the moon.");
    }
    elsif ($stage eq 'UF') {
        plugin::BlueText("The stone beneath Norrath shifts; the Underfoot opens, and something vast turns in its sleep.");
    }
    elsif ($stage eq 'PostUF') {
        plugin::BlueText("The stone beneath Norrath falls silent; a road not yet written opens beyond the Underfoot.");
    }

    # Check if the objective value has changed
    if ($objective_changed) {

        # Send messages only if there was a change
        plugin::YellowText("You have gained a progression flag!");
        plugin::BlueText("Your memories become more clear, you see the way forward drawing closer.");

        # Check if the stage is now complete
        if (is_stage_complete($client, $stage)) {       
            plugin::YellowText("You have completed a progression stage!");
            plugin::BlueText("Your memories gain sudden, sharp focus. You see the path forward.");

            if (plugin::IsSeasonal($client)) {
                quest::set_data($client->AccountID() . "-progression-title-$stage", 1);
            }
            
            if ($stage eq 'RoK') {
                $client->UnlockWaypoint("dreadlands");
            }

            if ($stage eq 'SoV') {
                $client->KeyRingAdd(20884);
                $client->UnlockWaypoint("iceclad");
            }

            # PoP no longer grants keyring 22198 (The Scepter of Shadows):
            # Vex Thal entry is the scepter quest chain / keyed umbral door.
            # Existing keyring rows were kept (grandfathered).

            UpdateCharMaxLevel($client);
            UpdateRaceClassLocks($client);
        }
    }

    return 1;
}

# Returns 1 if the client has completed all objectives needed to unlock the indicated stage
# Optional final parameter is used to inform player if they fail the check
# Example; is_stage_complete($client, 'SoL') == 1 indicates that the player has unlocked access to Luclin.
sub is_stage_complete {
    my ($client, $stage, $inform) = @_;
    $inform //= 0; # Set to 0 if not defined

    # Return false if the stage is not valid
    unless (exists $VALID_STAGES{$stage}) {
        quest::debug("ERROR: Invalid stage: $stage for " . $client->GetCleanName());
        return 0;
    }

    if (plugin::IsSeasonal($client) || plugin::MultiClassingEnabled()) {
        if (is_time_locked($stage)) {
            return 0;
        }
    }

    # Get the current progress flag using the new getter
    my $progress_flag = GetProgressFlag($client, $stage);

    # Deserialize and then convert keys to lowercase
    my %raw_objective_progress = plugin::DeserializeHash($progress_flag);
    my %objective_progress = map { lc($_) => $raw_objective_progress{$_} } keys %raw_objective_progress;

    # Check prerequisites
    foreach my $prerequisite (@{$STAGE_PREREQUISITES{$stage}}) {
        my $lc_prerequisite = lc($prerequisite);

        unless ($objective_progress{$lc_prerequisite}) {
            #quest::debug("Prerequisite not met: $lc_prerequisite");
            if ($inform) {
                $client->Message(263, "You are not yet ready to experience that memory.");
            }
            return 0;
        }
        #quest::debug("Prerequisite met: $lc_prerequisite");
    }

    # If all prerequisites are met
    #quest::debug("All prerequisites for stage $stage have been met");
    return 1;
}

# This one ignores time-lock
sub is_stage_complete_2 {
    my ($client, $stage, $inform) = @_;
    $inform //= 0; # Set to 0 if not defined

    # Return false if the stage is not valid
    unless (exists $VALID_STAGES{$stage}) {
        quest::debug("ERROR: Invalid stage: $stage for " . $client->GetCleanName());
        return 0;
    }

    # Get the current progress flag using the new getter
    my $progress_flag = GetProgressFlag($client, $stage);

    # Deserialize and then convert keys to lowercase
    my %raw_objective_progress = plugin::DeserializeHash($progress_flag);
    my %objective_progress = map { lc($_) => $raw_objective_progress{$_} } keys %raw_objective_progress;

    # Check prerequisites
    foreach my $prerequisite (@{$STAGE_PREREQUISITES{$stage}}) {
        my $lc_prerequisite = lc($prerequisite);

        unless ($objective_progress{$lc_prerequisite}) {
            quest::debug("Prerequisite not met: $lc_prerequisite");
            if ($inform) {
                $client->Message(263, "You are not yet ready to experience that memory.");
            }
            return 0;
        }
        quest::debug("Prerequisite met: $lc_prerequisite");
    }

    # If all prerequisites are met
    #quest::debug("All prerequisites for stage $stage have been met");
    return 1;
}

sub is_time_locked {
    # Return 1 if locked, 0 if unlocked
    my $stage = shift;
    my $client = plugin::val('client');

    if (plugin::IsNMS()) {
        # NMS (multiclass) servers unlock stages via %NMS_UNLOCKED_STAGES; anything not
        # listed there is time-locked regardless of kill flags.
        return $NMS_UNLOCKED_STAGES{$stage} ? 0 : 1;
    }

    if ($stage eq 'RoK') {       
        return 0;
    }

    if ($stage eq 'SoV') {
        return 0;
    }

    if ($stage eq 'SoL') {
        return 0;
    }

    if ($stage eq 'PoP') {
        return 0;
    }

    if ($stage eq 'FNagafen') {
        return 0;
    }

    if ($stage eq 'GoD') {
        return 1;
    }

    # .. etc

    return !(quest::get_data("season-$stage-unlocked"));

    return 1;
}

sub is_eligible_for_race {
    my $client = shift;
    my $race   = shift // $client->GetRace();

    # Iksar
    if ($race == $IKSAR && !is_stage_complete($client, 'RoK')) {
        return 0;
    }

    # Vah Shir
    if ($race == $VAH_SHIR && !is_stage_complete($client, 'SoL')) {
        return 0;
    }

    # Drakkin
    if ($race == $DRAKKIN) {
        return 0;
    }

    # Guktan
    if ($race == $GUKTAN) {
        return 0;
    }

    return 1;
}

sub is_eligible_for_class {
    my $client = shift;
    my $class  = shift // $client->GetClass();

    if ($class == $BEASTLORD && !is_stage_complete($client, 'PoP')) {
        return 0;
    }

    # Vah Shir
    if ($class == $BERSERKER && !is_stage_complete($client, 'SoL')) {
        return 0;
    }

    return 1;
}

sub is_eligible_for_zone {
    my ($client, $zone_name, $inform) = @_;
    $inform //= 0; # Set to 0 if not defined

    if ($client->GetGM()) {
        return 1;
    }

    # Check if the zone exists in the atlas
    if (exists $atlas{$zone_name}) {
        # Use is_stage_complete to check if the client has completed the required stage
        
        return is_stage_complete($client, $atlas{$zone_name}, $inform);
    } else {
        # If the zone is not in the atlas, assume it's accessible or handle as needed
        #quest::debug("ERROR: Zone $zone_name not found in Atlas");
        return 1;
    }
}

sub is_valid_stage {
    my $stage_name = shift;
    if (exists $VALID_STAGES{$stage_name}) {
        return 1;
    } else {
        quest::debug("ERROR: NON-VALID PROGRESSION STAGE WAS CHECKED!");
        return 0;
    }
}

# Returns the destination zone of a specified door
sub get_target_door_zone {
    my ($zonesn, $doorid, $version) = @_;
    my $return_value = "";

    my $dbh = plugin::LoadMysql();
    my $sth = $dbh->prepare('SELECT * FROM doors WHERE zone = ? AND doorid = ? AND version = ?');

    $sth->execute($zonesn, $doorid, $version);

    if (my $row = $sth->fetchrow_hashref()) {
       $return_value = $row->{dest_zone};
    }

    $sth->finish();
    $dbh->disconnect();

    return $return_value;
}

sub UpdateCharMaxLevel
{
    my $client = shift;
    my $update = 0;
    my $CharMaxLevel = $client->GetBucket("CharMaxLevel") || 51;

    if (plugin::IsNMS()) {
        $CharMaxLevel = $client->GetBucket("CharMaxLevel") || 50;
    }

    # Level cap raises per progression stage (max-reached). Stages not listed here
    # (GoD/DoN -> 65, DoD/PoR/TBS -> 70/75 via the raise points) simply don't raise the cap.
    # Order matters only for clarity; the last satisfied stage in ascending-cap order wins.
    my @CAP_RAISES = (
        ['RoK', 60],
        ['PoP', 65],
        ['OoW', 70],
        ['TSS', 75],
        ['SoF', 80],
        ['SoD', 85],
    );

    if (plugin::IsSeasonal($client)) {
        $CharMaxLevel = 51;

        if (plugin::IsNMS()) {
            $CharMaxLevel = $client->GetBucket("CharMaxLevel") || 50;
        }

        foreach my $raise (@CAP_RAISES) {
            my ($stage, $cap) = @$raise;
            if (is_stage_complete($client, $stage) && !is_time_locked($stage)) {
                $CharMaxLevel = $cap;
            }
        }
    } else {
        foreach my $raise (@CAP_RAISES) {
            my ($stage, $cap) = @$raise;
            if (is_stage_complete($client, $stage)) {
                $CharMaxLevel = $cap;
            }
        }
    }

    my $old_max = $client->GetBucket("CharMaxLevel");
    if (($old_max || 0) != $CharMaxLevel) {
        $client->SetBucket("CharMaxLevel", $CharMaxLevel);        
        if (defined $old_max) {
            plugin::YellowText("Your Level Cap has been set to $CharMaxLevel.");
        }
    }
}

sub GrantDrakkinBreathWeapon {
    my $client = shift;
    return unless $client;

    if ($client->GetRace() != $DRAKKIN) {
        return;
    }

    # Drakkin-only racial breath weapons, granted as an AA line.
    # Each heritage (color) has its own AA with a 13-rank progression:
    #   rank 1 at lvl 5, rank 2 at lvl 10, ... rank 13 at lvl 65.
    # Heritage ID -> AA id (client heritage order per playercustomization.txt
    # and the EQEmulator Drakkin bloodline numbering):
    #   0 Atathus   (Red)    -> 590
    #   1 Draton'ra (Black)  -> 591
    #   2 Osh'vir   (Blue)   -> 592
    #   3 Venesh    (Green)  -> 593
    #   4 Mysaphar  (White)  -> 594
    #   5 Keikolin  (Gold)   -> 595
    my %breath_aa = (
        0 => 590,
        1 => 591,
        2 => 592,
        3 => 593,
        4 => 594,
        5 => 595,
    );

    my $heritage = $client->GetDrakkinHeritage();
    my $aa_id    = $breath_aa{$heritage};

    # Unknown/out-of-range heritage - default to Venesh so the character still
    # gets a breath weapon rather than silently missing out.
    if (!$aa_id) {
        $aa_id = 593;
    }

    # Number of ranks earned: rank n is granted at level 5 + 5*(n-1).
    # e.g. lvl 5 -> 1 rank, lvl 10 -> 2 ranks, ..., lvl 65 -> 13 ranks.
    my $level = $client->GetLevel();
    my $ranks = int($level / 5);
    if ($ranks > 13) {
        $ranks = 13; # cap at rank 13 (level 65); ranks 14-15 (lvl 70/75)
                     # are quest-only: see the Breath of <Lineage> tasks.
    }

    # Never downgrade a quest-earned rank: GrantAlternateAdvancementAbility
    # rewrites the stored rank to $ranks, so skip the grant when the
    # character already ranks higher (Breath XIV/XV quests 600260-600271).
    my %breath_first_rank = (
        590 => 20000,
        591 => 20013,
        592 => 20026,
        593 => 20039,
        594 => 20052,
        595 => 20065,
    );
    my $first_rank = $breath_first_rank{$aa_id};
    if (defined($first_rank) && $client->GetAA($first_rank) >= $ranks) {
        return;
    }

    # Ranks 1-13 are now earned by quest: the shared "Strengthening the Blood"
    # tasks 600500-600512, offered by each drakkin's own ancestor in Crescent
    # Reach at level 5*N while the character holds rank N-1. The ancestor grants
    # the rank on the reward hail (see Release-NMS-Quests/crescent/#*_the_*.pl).
    # Keep the auto-grant disabled so the quest ladder is the real path; if you
    # want the old auto-grant back, restore the call below.
    #
    # if ($ranks > 0) {
    #     $client->GrantAlternateAdvancementAbility($aa_id, $ranks, 1);
    # }
}

sub ConvertFlags {
    my $client = shift;
    
    # Old Flag Data
    $expansion = quest::get_data($client->AccountID() . "-kunark-flag") || 0;

    if ($expansion && !plugin::IsSeasonal($client)) {
        # Kunark
        if (!is_stage_complete($client, 'RoK')) {
            if ($expansion > 2 || quest::get_data($client->AccountID() . "nag")) {
                SetSubflag($client, 'RoK', 'Lord Nagafen', 1);
            }

            if ($expansion > 2 || quest::get_data($client->AccountID() . "vox")) {
                SetSubflag($client, 'RoK', 'Lady Vox', 1);
            }
        }
        
        # Velious
        if (!is_stage_complete($client, 'SoV')) {
            if ($expansion > 3 || quest::get_data($client->AccountID() . "trak")) {
                SetSubflag($client, 'SoV', 'Trakanon', 1);
            }

            if ($expansion > 3 || quest::get_data($client->AccountID() . "tal")) {
                SetSubflag($client, 'SoV', 'Talendor', 1);
            }

            if ($expansion > 3 || quest::get_data($client->AccountID() . "goren")) {
                SetSubflag($client, 'SoV', 'Gorenaire', 1);
            }

            if ($expansion > 3 || quest::get_data($client->AccountID() . "sev")) {
                SetSubflag($client, 'SoV', 'Severilous', 1);
            }
        }

        # Luclin
        if (!is_stage_complete($client, 'SoL')) {
            if ($expansion > 14 || quest::get_data($client->AccountID() . "sky")) {
                SetSubflag($client, 'SoL', 'Lord Yelinak', 1);
            }

            if ($expansion > 14 || quest::get_data($client->AccountID() . "sleepers")) {
                SetSubflag($client, 'SoL', 'Tukaarak the Warder', 1);
            }

            if ($expansion > 14 || quest::get_data($client->AccountID() . "sle")) {
                SetSubflag($client, 'SoL', 'Nanzata the Warder', 1);
            }

            if ($expansion > 14 || quest::get_data($client->AccountID() . "slee")) {
                SetSubflag($client, 'SoL', 'Ventani the Warder', 1);
            }

            if ($expansion > 14 || quest::get_data($client->AccountID() . "sleep")) {
                SetSubflag($client, 'SoL', 'Hraashna the Warder', 1);
            }

            if ($expansion > 14 || quest::get_data($client->AccountID() . "wuo")) {
                SetSubflag($client, 'SoL', 'Wuoshi', 1);
            }

            if ($expansion > 14 || quest::get_data($client->AccountID() . "kla")) {
                SetSubflag($client, 'SoL', 'Klandicar', 1);
            }

            if ($expansion > 14 || quest::get_data($client->AccountID() . "zla")) {
                SetSubflag($client, 'SoL', 'Zlandicar', 1);
            }
        }

        # Planes of Power
        if (!is_stage_complete($client, 'PoP')) {
            if ($expansion > 19 || quest::get_data($client->AccountID() . "deep")) {
                SetSubflag($client, 'PoP', 'Thought Horror Overfiend', 1);
            }

            if ($expansion > 19 || quest::get_data($client->AccountID() . "akh")) {
                SetSubflag($client, 'PoP', 'The Insanity Crawler', 1);
            }

            if ($expansion > 19 || quest::get_data($client->AccountID() . "griegs")) {
                SetSubflag($client, 'PoP', 'Grieg Veneficus', 1);
            }

            if ($expansion > 19 || quest::get_data($client->AccountID() . "ssraone")) {
                SetSubflag($client, 'PoP', 'Xerkizh the Creator', 1);
            }

            if ($expansion > 19 || quest::get_data($client->AccountID() . "ssratwo")) {
                SetSubflag($client, 'PoP', 'Emperor Ssraeshza', 1);
            }
        }

        # Gates of Discord
        if (!is_stage_complete($client, 'GoD')) {
            if ($expansion >= 20 || quest::get_data($client->AccountID() . "-saryrn-flag") || quest::get_data($client->AccountID() . "-quarm-kill")) {
                SetSubflag($client, 'GoD', 'Saryrn', 1);
            }
        }

        # Fabled Nagafen
        if (!is_stage_complete($client, 'FNagafen') && $expansion >= 20) {
            SetSubflag($client, 'FNagafen', 'Quarm', 1);
        }

        UpdateRaceClassLocks($client);
    }    
}

sub delete_all_flags {
    my $client = shift;

    # List all stages and their specific subflags used in ConvertFlags
    my %flags_to_delete = (
        "kunark-flag" => 1,
        "nag" => 1,
        "vox" => 1,
        "trak" => 1,
        "tal" => 1,
        "goren" => 1,
        "sev" => 1,
        "sky" => 1,
        "sleepers" => 1,
        "sle" => 1,
        "slee" => 1,
        "sleep" => 1,
        "wuo" => 1,
        "kla" => 1,
        "zla" => 1,
        "deep" => 1,
        "akh" => 1,
        "griegs" => 1,
        "ssraone" => 1,
        "ssratwo" => 1,
        "saryrn-flag" => 1,
        "quarm-kill" => 1
    );

    # Go through each flag and delete it
    foreach my $flag_suffix (keys %flags_to_delete) {
        my $key = $client->AccountID() . $flag_suffix;
        quest::delete_data($key);  # Assuming quest::delete_data is the correct method to remove data
    }
}


sub UpdateRaceClassLocks {
    my $client = shift;
    my $account_progression = quest::get_data($client->AccountID() . "-account-progression") || 0;

    if ($account_progression < 1 && is_stage_complete($client, 'RoK')) {
        quest::set_data($client->AccountID() . "-account-progression", 1);
    }

    if ($account_progression < 2 && is_stage_complete($client, 'SoV')) {
        quest::set_data($client->AccountID() . "-account-progression", 2);
    }

    if ($account_progression < 3 && is_stage_complete($client, 'SoL')) {
        quest::set_data($client->AccountID() . "-account-progression", 3);
    }

    if ($account_progression < 4 && is_stage_complete($client, 'PoP')) {
        quest::set_data($client->AccountID() . "-account-progression", 4);
    }

    if ($account_progression < 5 && is_stage_complete($client, 'GoD')) {
        quest::set_data($client->AccountID() . "-account-progression", 5);
    }

    if ($account_progression < 6 && is_stage_complete($client, 'OoW')) {
        quest::set_data($client->AccountID() . "-account-progression", 6);
    }

    if ($account_progression < 7 && is_stage_complete($client, 'DoN')) {
        quest::set_data($client->AccountID() . "-account-progression", 7);
    }
}

sub ValidProgInstance {
    my ($zoneid, $instanceid, $instanceversion) = @_;

    if ($instanceversion || $instanceid) {
        return 1;
    } else {
        return 0;
    }
}

# ---------------------------------------------------------------------------
# First-guild kill announcements (progression memory hail mob, NPC 26000)
#
# When a progression raid boss dies, its memory hail mob spawns on the corpse.
# If the memory belongs to a capstone boss below and the killer was a non-GM,
# guilded player, the world gets a first-guild announcement once per boss.
# The killing guild id is threaded to the memory via the "Killer-Guild-ID"
# entity variable, and global/26000.pl calls MemoryCongrats() on a short delay
# after spawn. GM kills (Admin >= 80) never claim a record.
# ---------------------------------------------------------------------------
my %MEMORY_CAPSTONES = (
    'lord nagafen'                 => 'Lord Nagafen',
    'lady vox'                     => 'Lady Vox',
    'trakanon'                     => 'Trakanon',
    'gorenaire'                    => 'Gorenaire',
    'severilous'                   => 'Severilous',
    'talendor'                     => 'Talendor',
    'klandicar'                    => 'Klandicar',
    'zlandicar'                    => 'Zlandicar',
    'wuoshi'                       => 'Wuoshi',
    'dozekar the cursed'           => 'Dozekar the Cursed',
    'kelorek`dar'                  => 'Kelorek`Dar',
    'thought horror overfiend'     => 'Thought Horror Overfiend',
    'the insanity crawler'         => 'The Insanity Crawler',
    'grieg veneficus'              => 'Grieg Veneficus',
    'xerkizh the creator'          => 'Xerkizh the Creator',
    'emperor ssraeshza'            => 'Emperor Ssraeshza',
    'emperorssraeshza'             => 'Emperor Ssraeshza',
    'saryrn'                       => 'Saryrn',
    'tunat`muram cuu vauax'        => 'Tunat`Muram Cuu Vauax',
    'anguish'                      => 'Overlord Mata Muram',
    'xegony'                       => 'Xegony',
    'coirnav the avatar of water'  => 'Coirnav the Avatar of Water',
    'fennin ro the tyrant of fire' => 'Fennin Ro the Tyrant of Fire',
    'rathe council'                => 'The Rathe Council',
    'agnarr the storm lord'        => 'Agnarr the Storm Lord',
    'warlord imal ojun'            => 'Warlord Imal Ojun',
    'vishimtar the fallen'         => 'Vishimtar the Fallen',
    'mayong mistmoore dreadspire'  => 'Mayong Mistmoore of the Demi-Plane',
    'deathknell'                   => 'Ayonae Ro of Deathknell',
    'dyn`leth'                     => 'Dyn`Leth',
    'solusek ro'                   => 'Solusek Ro',
    'mayong mistmoore'             => 'Mayong Mistmoore',
    'kerafyrm'                     => 'Kerafyrm the Sleeper',
    'kerafyrm-crystallos'          => 'Kerafyrm of Crystallos',
    'quarm'                        => 'Quarm',
    'lord brekt'                   => 'Lord Brekt, Rider of Discord',
    'the first creation'           => 'The First Creation',
);

# Resolves the guild id of the player credited with a death for first-kill
# announcements. Returns 0 when the killer is not a client (or a pet's owner),
# or when the killer is a GM (Admin >= 80) so GM kills never claim records.
# Only valid inside EVENT_DEATH / EVENT_DEATH_COMPLETE context (reads the
# exported $killer_id from the calling quest event).
sub get_memory_killer_guild_id {
    my ($entity_list) = @_;

    my $killer_id = plugin::val('$killer_id');
    return 0 if !$killer_id;

    my $killer = $entity_list ? $entity_list->GetMobByID($killer_id) : undef;
    return 0 if !$killer;

    if ($killer->IsClient()) {
        my $killer_client = $killer->CastToClient();
        return 0 if $killer_client->Admin() >= 80;
        return $killer_client->GuildID() || 0;
    }

    if ($killer->IsPet()) {
        my $owner = $killer->GetOwner();
        if ($owner && $owner->IsClient()) {
            my $owner_client = $owner->CastToClient();
            return 0 if $owner_client->Admin() >= 80;
            return $owner_client->GuildID() || 0;
        }
    }

    return 0;
}

# Called by global/26000.pl shortly after the memory mob spawns (delayed so
# the spawner's SetEntityVariable calls are guaranteed visible). Announces the
# first non-GM guild kill for capstone bosses, keyed per boss in data_buckets.
sub MemoryCongrats {
    my ($npc) = @_;

    return if !$npc;

    my $stage    = $npc->GetEntityVariable("Stage-Name");
    my $flag     = $npc->GetEntityVariable("Flag-Name");
    my $guild_id = $npc->GetEntityVariable("Killer-Guild-ID");

    $stage    = '' if !defined $stage;
    $flag     = '' if !defined $flag;
    $guild_id = 0  if !defined $guild_id;

    return if $flag eq '' || $guild_id !~ /^\d+$/ || $guild_id == 0;

    my $display = $MEMORY_CAPSTONES{lc($flag)};
    return if !$display;

    my $slug = lc($flag);
    $slug =~ s/[^a-z0-9]+/-/g;
    $slug =~ s/^-+//;
    $slug =~ s/-+$//;

    my $key = "First-Kill-$stage-$slug";
    my $existing = quest::get_data($key) // '';
    return if $existing ne '';

    quest::set_data($key, $guild_id);
    quest::we(5, "Congratulations to [" . quest::getguildnamebyid($guild_id) . "] for being the first guild to defeat $display!");
}

# ---------------------------------------------------------------------------
# Memory hail mob (npc_types 26000, "A Little Bird" as of v509).
#
# The mob is quest-spawned on a raid boss corpse (lua_modules/nms_memory.lua and
# plugin::handle_death below) and is now called the same thing as the zone
# herald fleet, so its behavior cannot live in a name-keyed script: NPC scripts
# resolve zone-dir-before-global and id-before-name (GetQIByNPCQuest in
# zone/quest_parser_collection.cpp), so bazaar/A_Little_Bird.pl (the newbie
# greeter) or potimea/A_Little_Bird.pl (the herald) would otherwise capture the
# memory mob. The three subs stay here, and the id-keyed shims
# (global/26000.pl, bazaar/26000.pl, potimea/26000.pl) delegate to them.
# ---------------------------------------------------------------------------

# EVENT_SPAWN: arm the 20 minute despawn, queue the first-guild congrats, lock
# the expedition, and settle the mob on the ground at the corpse.
sub MemorySpawn {
    my ($npc) = @_;
    return if !$npc;

    quest::settimer(1, 1200);
    quest::settimer(2, 3); # deferred first-guild congrats; spawner sets entity vars after spawn
    quest::emote("rises from the corpse and stares around, as if waiting...");

    my $expedition = quest::get_expedition();
    if ($expedition && plugin::IsNMS()) {
        $expedition->SetLocked(1);
    }

    $npc->MoveTo($npc->GetX(), $npc->GetY(), $npc->FindGroundZ($npc->GetX(), $npc->GetY()));
}

# EVENT_SAY: the flag write. Stage/flag names come from the spawner's entity
# variables so one npc type serves every capstone.
sub MemoryHail {
    my ($client, $npc, $text) = @_;
    return if !$client || !$npc;
    return if !defined $text || $text !~ /hail/i;

    my $flag_stage = $npc->GetEntityVariable("Stage-Name");
    my $flag_name  = $npc->GetEntityVariable("Flag-Name");

    return if !defined $flag_name || $flag_name eq '';

    $flag_name = 'emperor ssraeshza' if $flag_name eq 'emperorssraeshza';

    quest::debug("flag_stage: $flag_stage, flag_name: $flag_name");

    if (plugin::IsSeasonal($client) || plugin::MultiClassingEnabled()) {
        my $zoneid          = plugin::val('$zoneid');
        my $instanceid      = plugin::val('$instanceid');
        my $instanceversion = plugin::val('$instanceversion');

        if (!plugin::ValidProgInstance($zoneid, $instanceid, $instanceversion)) {
            plugin::YellowText("You may only advance your progression within an instance.");
            return;
        }
    }

    # SetSubflag only speaks when the stored value changes, so a player who
    # already carries this memory gets no reaction from the bird at all --
    # exactly what a working first-hail and a broken NPC both look like.
    # Remember whether it was already known and answer the hail either way.
    my $already_known = plugin::GetSubflag($client, $flag_stage, $flag_name) ? 1 : 0;

    my $written = plugin::SetSubflag($client, $flag_stage, $flag_name);

    # Optional second flag pair (e.g. Tunat`Muram opens both OoW and DoD on one hail)
    my $flag_stage_2 = $npc->GetEntityVariable("Stage-Name-2");
    my $flag_name_2  = $npc->GetEntityVariable("Flag-Name-2");
    if (defined $flag_stage_2 && defined $flag_name_2 && $flag_stage_2 ne '' && $flag_name_2 ne '') {
        plugin::SetSubflag($client, $flag_stage_2, $flag_name_2);
    }

    if ($written) {
        my $who = $client->GetCleanName();
        # Fabled kills use the fabled_* subflags, which are deliberately not in
        # %MEMORY_CAPSTONES (they are not first-guild capstones). Give the bird a
        # proper name for them instead of echoing the raw flag.
        my %fabled_display = (
            'fabled_nagafen'    => 'Lord Nagafen',
            'fabled_vox'        => 'Lady Vox',
            'fabled_trakanon'   => 'Trakanon',
            'fabled_gorenaire'  => 'Gorenaire',
            'fabled_severilous' => 'Severilous',
            'fabled_talendor'   => 'Talendor',
        );
        my $display = $MEMORY_CAPSTONES{lc($flag_name)} || $fabled_display{lc($flag_name)} || $flag_name;
        if ($already_known) {
            quest::say("A little bird already carries the rumor of $display for you, $who.");
        } else {
            quest::say("A little bird has tucked the rumor of $display beneath its wing, $who. It is yours to keep.");
        }
    }

    if (lc($flag_name) eq 'lord nagafen' && $client->IsTaskActivityActive(4, 5)) {
        $client->UpdateTaskActivity(4, 5, 1);
    }

    if (lc($flag_name) eq 'lady vox' && $client->IsTaskActivityActive(4, 6)) {
        $client->UpdateTaskActivity(4, 6, 1);
    }
}

# EVENT_TIMER: timer 2 announces the first-guild kill, any other timer is the
# 20 minute despawn.
sub MemoryTimer {
    my ($npc, $timer) = @_;
    return if !$npc;

    if ($timer == 2) {
        quest::stoptimer(2);
        plugin::MemoryCongrats($npc);
        return;
    }

    quest::emote("vanishes.");
    quest::depop();
}

# Mirrors the server's CleanMobName(): "_" -> space, then drop everything that is not a letter,
# a backtick or a space (trailing spawn digits, "#", etc.). Feed it GetOrigName() so a mob that was
# renamed after spawning (a Fabled promotion) still resolves to its normal name.
sub CleanNpcName {
    my $n = shift // '';
    $n =~ s/_/ /g;
    $n =~ s/[^A-Za-z` ]//g;
    $n =~ s/^[#\s]+|[#\s]+$//g;
    return $n;
}

sub handle_death {
    my ($npc, $x, $y, $z, $entity_list) = @_;

    if (plugin::MultiClassingEnabled()) {
        my $zoneid          = plugin::val('$zoneid');
        my $instanceid      = plugin::val('$instanceid');
        my $instanceversion = plugin::val('$instanceversion');

        if (!plugin::ValidProgInstance($zoneid, $instanceid, $instanceversion)) {
            return;
        }
    }

    # Original (spawn-time) name, not the live one: a Fabled kill must still flag the normal named.
    my $npc_name = lc(CleanNpcName($npc->GetOrigName()));

    quest::debug("CleanName: $npc_name");

    $npc_name =~ s/^[#\s]+|[#\s]+$//g;

    if (plugin::subflag_exists($npc_name)) {        
        my $flag_mob = quest::spawn2(26000, 0, 0, $x, $y, ($z + 10), 0); # Spawn a flag mob
        my $new_npc = $entity_list->GetNPCByID($flag_mob);       
        
        $new_npc->SetEntityVariable("Flag-Name", $npc_name);
        $new_npc->SetEntityVariable("Stage-Name", plugin::get_subflag_stage($npc_name));

        my $killer_guild_id = plugin::get_memory_killer_guild_id($entity_list);
        if ($killer_guild_id) {
            $new_npc->SetEntityVariable("Killer-Guild-ID", $killer_guild_id);
        }
    }    
}

sub handle_killed_merit {
    # No-Op this. All flagging handled through hail mob (Gross tbh)
}

sub GetProgressFlag {
    my $client    = shift || plugin::val('$client');
    my $stage     = shift;
    my $season_id = plugin::GetSeasonID();
    my $seasonal  = plugin::IsSeasonal($client);

    if ($seasonal && $season_id) {
        # Get the Serialized account flag
        my $account_flag = quest::get_data($client->AccountID() . "-season-$season_id-progress-flag-$stage");
        my $character_flag = $client->GetBucket("progress-flag-$stage");

        if (length($character_flag) > length($account_flag)) {  
            quest::debug("Adapting Character Seasonal flag.");
            $account_flag = $character_flag;
            quest::set_data($client->AccountID() . "-season-$season_id-progress-flag-$stage", $character_flag);           
        }


        return $account_flag;        
    } else {
        return quest::get_data($client->AccountID() . "-progress-flag-$stage");
    }
}

sub SetProgressFlag {
    my ($client, $stage, $flag_value) = @_;
    my $season_id = plugin::GetSeasonID();
    my $seasonal  = plugin::IsSeasonal($client);

    if ($seasonal && $season_id) {
        # Set the Serialized account flag for the current season
        quest::set_data($client->AccountID() . "-season-$season_id-progress-flag-$stage", $flag_value);

        my $regular_flag = quest::get_data($client->AccountID() . "-progress-flag-$stage");

        if (length($flag_value) > length ($regular_flag)) {
            # also set the regular flag
            quest::set_data($client->AccountID() . "-progress-flag-$stage", $flag_value);
        }
    } else {
        # Set the regular progress flag
        quest::set_data($client->AccountID() . "-progress-flag-$stage", $flag_value);
    }
}

# Case-insensitive stage-name lookup over @STAGES
sub ResolveStageName {
    my $wanted = lc(shift // '');

    foreach my $stage (@STAGES) {
        return $stage if lc($stage) eq $wanted;
    }

    return undef;
}

# GM support tool: view, force-complete or clear a single stage of account progression.
# Adapted from upstream NMS-Release PR #12 to our stage-name model. It grants no waypoints
# or keys itself: CommonCharacterUpdate picks stage flags up for waypoints, and key rewards
# stay hand-granted per our progression policy (no 22198 auto-grants).
sub ProgressionCommand {
    my ($client, $args) = @_;
    $args //= '';
    $args =~ s/^\s+//;
    $args =~ s/\s+$//;

    # Acts on the targeted player, or the GM if no client is targeted
    my $target = $client;
    if ((my $tar = $client->GetTarget()) && $tar->IsClient()) {
        $target = $tar->CastToClient();
    }

    my ($action, $stage_arg) = $args =~ /^(\S*)\s*(.*)$/;
    $action = lc($action // '');

    if ($action eq 'set' || $action eq 'clear') {
        my $stage = ResolveStageName($stage_arg);
        unless ($stage) {
            $client->Message(13, "Unknown stage '$stage_arg'. Stages: " . join(', ', @STAGES));
            return;
        }

        if ($action eq 'set') {
            unless (exists $STAGE_PREREQUISITES{$stage} && @{$STAGE_PREREQUISITES{$stage}}) {
                $client->Message(13, "Stage $stage has no objectives to complete.");
                return;
            }

            # Complete every prerequisite objective, keeping any extra flags already present
            my %flags = plugin::DeserializeHash(GetProgressFlag($target, $stage) // '');
            foreach my $objective (@{$STAGE_PREREQUISITES{$stage}}) {
                $flags{$objective} = 1;
            }
            SetProgressFlag($target, $stage, plugin::SerializeHash(%flags));

            $client->Message(15, "Progression: $stage set complete for " . $target->GetCleanName() . ".");
            plugin::CommonCharacterUpdate($target);
        } else {
            SetProgressFlag($target, $stage, '');
            $client->Message(15, "Progression: $stage cleared for " . $target->GetCleanName() . ".");
        }

        if ($target != $client) {
            $target->Message(15, "Your $stage progression was " . ($action eq 'set' ? 'completed' : 'cleared') . " by a GM.");
        }
        return;
    }

    if ($action ne '' && $action ne 'list') {
        $client->Message(13, "Usage: #progression [list|set <stage>|clear <stage>]");
        return;
    }

    # No args or list: show every stage with saylinks for set/clear
    $client->Message(15, "Progression of " . $target->GetCleanName() . " (target or yourself):");
    foreach my $stage (@STAGES) {
        my $done = is_stage_complete_2($target, $stage) ? "X" : " ";
        $client->Message(15, "[$done] $stage  "
            . quest::saylink("#progression set $stage", 1, "[set]")
            . " " . quest::saylink("#progression clear $stage", 1, "[clear]"));
    }
}

# ---------------------------------------------------------------------------
# The Forsaken's Feather catch-up grant (Xebuxoruk -> A_Little_Bird).
#
# One-shot "caught up on flagging" for a hand-in token (item 9921016,
# migration v406): completes every objective of the stages Classic through
# Plane of Time PLUS the elemental-god catch-up stages (GoD = Saryrn; DoN
# and LDoN = the five elemental gods, the same objectives as the PoP
# elementals), the full pop.flags.* web at its exact required values, the
# PoP zone flags through potimea/potimeb, and the physical zone keys
# Classic -> PoTime.
#
# Deliberately out of scope: OoW and later stages, the deeper GoD gate
# buckets (god.flags.sewers/.kt/.qvic/.txevu) and the GoD key items -- the
# player continues Gates of Discord progression from here. Unlike the GM
# tool above, this grant DOES hand out keys -- owner decision 2026-11-14.
#
# Gap-filling by design, so it is safe for characters with existing
# progress:
#   - SetSubflag is only called for objectives that are not set yet (its
#     stage-completion side effects -- titles, waypoints, level cap,
#     race/class locks, SoV keyring -- fire on real change only, and
#     skipping already-set objectives keeps the message flood honest);
#   - pop.flags.* buckets are overwritten with their canonical values,
#     never downgraded (door checks are exact-equality against these);
#   - SetZoneFlag re-sets harmlessly;
#   - KeyRingAdd is duplicate-safe (zone/client.cpp checks KeyRingCheck
#     first); inventory copies of key items are left alone.
# Nothing is ever removed.
#
# Scoping: stage flags and pop.flags.* are per-ACCOUNT (the server's
# existing <accountid>-progress-flag-<stage> model); zone flags and the
# keyring are per-CHARACTER -- alts inherit the flags but need their own
# hand-in for keys and zone flags.
#
# The key list includes the Scepter of Shadows (22198) BY OWNER DECISION:
# it re-opens the auto-grant that v314 closed -- the VT quest chain still
# works, it just stops being the only source. The rest of the key list is
# the doors.keyitem enumeration (2026-11-14) filtered to classic -> PoTime
# zones, plus the script-checked Howling Stone key (17274: charasis
# CLICKDOOR checks KeyRingCheck first).
#
# Call modes:
#   GrantProgressionThroughPoTime($client)     -- grant; returns 1 if
#                                                 anything was granted, 0
#                                                 if the caller already
#                                                 has all of it.
#   GrantProgressionThroughPoTime($client, 1)  -- dry run: grants nothing,
#                                                 reports whether a real
#                                                 grant would change
#                                                 anything (the hand-in
#                                                 NPC refuses and returns
#                                                 the item on 0).
# ---------------------------------------------------------------------------

my @GRANT_STAGES = qw(RoK SoV SoL PoP GoD DoN LDoN);

# pop.flags.* -> exact required value. Source of truth: potranquility/
# player.lua door_requirements (askr = 4; behemoth, codecay, saryrn = 2;
# everything else 1) -- same keys and values as the Librarian's lists.
my %POP_FLAG_GRANT = (
    hedge      => 1,  construct   => 1,  terris     => 1,  poxbourne => 1,
    adler      => 1,  grummus     => 1,  elder      => 1,
    codecay    => 2,  bertox      => 1,
    mavuin     => 1,  tribunal    => 1,  valor      => 1,
    xanamech   => 1,
    behemoth   => 2,
    shadyglade => 1,  newleaf     => 1,  saryrn     => 2,
    askr       => 4,  agnarr      => 1,  karana     => 1,  aerin     => 1,
    faye       => 1,  trell       => 1,  garn       => 1,  marr      => 1,
    tallon     => 1,  vallon      => 1,  rallos     => 1,  librarian => 1,
    arlyxir    => 1,  dresolik    => 1,  jiva       => 1,  rizlona   => 1,
    xuzl       => 1,  solusek     => 1,  fennin     => 1,  xegony    => 1,
    coirnav    => 1,  arbitor     => 1,  rathe      => 1,
    maelin     => 1,
);

# Zone flags for the potranquility portal destinations plus potimea (219)
# and potimeb (223) -- zoneidnumber values verified 2026-11-14.
my @GRANT_ZONE_FLAGS = (
    200,             # codecay
    207,             # potorment
    208, 210,        # povalor, postorms
    209, 211, 212,   # bothunder, hohonora, solrotower
    213, 214, 217,   # powar, potactics, pofire
    215, 216, 218,   # poair, powater, poeartha
    222,             # poearthb
    219, 223,        # potimea, potimeb
);

# Physical zone keys Classic -> PoTime: doors.keyitem enumeration
# (2026-11-14) filtered to atlas stages RoK/SoV/SoL/PoP plus classic zones,
# plus the script-checked Howling Stone key. GoD and later keys (ikkinz,
# tipt, txevu, mechanotus, dragonscale, westkorlach) are deliberately
# excluded.
my @GRANT_KEYS = (
    # Classic
    20361, 20362, 20363,                                # Befallen
    12267,                                              # Highkeep
    20441, 20442, 20443, 20444, 20445,                  # Najena
    20029,                                              # Qeynos
    20911, 20912, 20913, 20914, 20915, 20916,           # Plane of Sky
    20917, 20918, 20919,
    # Kunark
    12708, 12710, 12711, 12712, 12713,                  # Droga
    12961, 20886,                                       # City of Mist
    17274,                                              # Key of Charasis (Howling Stone)
    20511, 20512, 20513, 20514, 20515, 20516,           # Charasis wings
    20883,                                              # Trakanon Idol (Sebilis)
    6378, 6379, 6380,                                   # Paineel / The Hole
    # Velious
    20033, 20034, 20035, 20036, 20037, 20038, 20039,    # Frozenshadow / CC
    27265,                                              # Sleeper's Key
    27650,                                              # Grieg's Key
    28060,                                              # Jaled Dar's Tomb Key
    28602,                                              # Shrine Key (Skyshrine)
    20884,                                              # Key of Veeshan
    # Luclin
    19710, 19711, 19719,                                # SSRA
    52007,                                              # Shar Vahl Cell Key
    8010,                                               # Vex Thal Palace Key
    22198,                                              # Scepter of Shadows (owner call)
    18392,                                              # Teleportation Crystal
    # Planes of Power
    25596,                                              # Crystalline Globe (povalor)
    22954,                                              # Screaming Sphere (potorment)
    28636,                                              # Gem-Etched Key (poeartha)
    28638,                                              # Wind Etched Key (poair)
    28999,                                              # Gryme's Crypt Key (podisease)
);

sub GrantProgressionThroughPoTime {
    my ($client, $dry_run) = @_;
    $dry_run //= 0;
    my $changed = 0;

    # 1) Stage objectives -- gap-filling only.
    foreach my $stage (@GRANT_STAGES) {
        next unless exists $STAGE_PREREQUISITES{$stage};
        foreach my $objective (@{$STAGE_PREREQUISITES{$stage}}) {
            next if GetSubflag($client, $stage, $objective);
            $changed = 1;
            SetSubflag($client, $stage, $objective, 1) unless $dry_run;
        }
    }

    # 2) The PoP flag web, at exact required values (never downgraded).
    foreach my $key (sort keys %POP_FLAG_GRANT) {
        my $required = $POP_FLAG_GRANT{$key};
        my $current  = $client->GetAccountBucket("pop.flags.$key");
        next if (($current // '') + 0) >= $required;
        $changed = 1;
        $client->SetAccountBucket("pop.flags.$key", $required) unless $dry_run;
    }

    # 3) Zone flags (per character).
    foreach my $zone_id (@GRANT_ZONE_FLAGS) {
        next if $client->HasZoneFlag($zone_id);
        $changed = 1;
        $client->SetZoneFlag($zone_id) unless $dry_run;
    }

    # 4) Keys (per character; KeyRingAdd is duplicate-safe anyway).
    foreach my $key_item (@GRANT_KEYS) {
        next if $client->KeyRingCheck($key_item);
        $changed = 1;
        $client->KeyRingAdd($key_item) unless $dry_run;
    }

    return $changed;
}
