# Spoiled_Creature.pl - The Bazaar (zone 151)
# Classic -> Luclin progression spoiler guide. NPC: Spoiled_Creature (12000214).
# READ-ONLY: this NPC never assigns tasks, summons items, sets flags or changes
# buckets. It only reads account stage flags and whether you own a key.
# Hail -> saylink hub -> quest::popup pages (chunked at ~3,300 chars).
#
# Every /loc written for players is in client /loc order (Y, X, Z).
# Database/map anchors are server X,Y,Z and only appear in comments.
#
# Placement: npc 12000214, spawngroup 5004508 spoiled_creature_bazaar, Bazaar v0
# (10,-679,25,h256); the same migration moved Blessed_Creature to (29,-653,25).
# Data checked against live peq and quest scripts 2026-12-25 (see
# Release-NMS-Deploy/spoiled-creature-guide-plan.md).
# Helpers: quest::saylink/quest::popup; plugin::NPCTell/GetSubflag/check_hasitem.

my @SC_STAGES = (
    ['RoK', 'Ruins of Kunark', [
        ['lord nagafen', 'Lord Nagafen'],
        ['lady vox',     'Lady Vox'],
    ]],
    ['SoV', 'Scars of Velious', [
        ['trakanon',   'Trakanon'],
        ['gorenaire',  'Gorenaire'],
        ['severilous', 'Severilous'],
        ['talendor',   'Talendor'],
    ]],
    ['SoL', 'Shadows of Luclin', [
        ['klandicar',           'Klandicar'],
        ['zlandicar',           'Zlandicar'],
        ['wuoshi',              'Wuoshi'],
        ['dozekar the cursed',  'Dozekar the Cursed'],
        ['kelorek`dar',         'Kelorek`Dar'],
    ]],
);

my @SC_KEY_LIST = (
    ['seb key',            20883, 'Trakanon Idol (Sebilis)'],
    ['howling stone',      17274, 'Hand of Glory (Charasis)'],
    ['vp key',             20884, 'Key of Veeshan (Veeshan\'s Peak)'],
    ['sleeper key',        27265, 'Sleeper\'s Key (Sleeper\'s Tomb)'],
    ['scepter of shadows', 22198, 'The Scepter of Shadows (Vex Thal)'],
    ['arx key',            3650,  'Arx Key (Arx Seru)'],
    ['ssra keys',          19719, 'Ring of the Shissar (Emperor\'s chamber)'],
);

sub sc_sl {
    my ($cmd, $label) = @_;
    $label = $cmd unless defined($label) && length($label);
    return '[' . quest::saylink($cmd, 1, $label) . ']';
}

sub sc_links {
    my $s = shift;
    $s =~ s/\{\{([^{}|]+)(?:\|([^{}]+))?\}\}/defined($2) && length($2) ? sc_sl($1, $2) : sc_sl($1)/ge;
    return $s;
}

sub sc_popup {
    my ($title, $html) = @_;
    $html = '' unless defined $html;
    $html =~ s/\r\n?/\n/g;
    $html =~ s/\n+/<br>/g;
    my @tokens = split /(?=<br>)/i, $html;
    my @chunks;
    my $cur = '';
    for my $tok (@tokens) {
        next unless length $tok;
        if (length($cur) && length($cur) + length($tok) > 3300) {
            push @chunks, $cur;
            $cur = '';
        }
        $cur .= $tok;
    }
    push @chunks, $cur if length $cur;
    @chunks = ('') unless @chunks;
    my $total = scalar @chunks;
    for my $i (0 .. $#chunks) {
        my $part = $total > 1 ? ' (' . ($i + 1) . '/' . $total . ')' : '';
        my $body = $chunks[$i];
        $body = '<c "#FFD700">' . $title . ' (continued)</c><br><br>' . $body if $i > 0;
        quest::popup($title . $part, $body);
    }
}

sub sc_stage_bits {
    my ($client, $stage_key) = @_;
    for my $s (@SC_STAGES) {
        next unless $s->[0] eq $stage_key;
        my @out;
        for my $o (@{ $s->[2] }) {
            my $done = plugin::GetSubflag($client, $stage_key, $o->[0]) ? 1 : 0;
            push @out, '<c "' . ($done ? '#00FF00' : '#FFAA00') . '">' . $o->[1]
                . ($done ? ' done' : ' needed') . '</c>';
        }
        return join(' · ', @out);
    }
    return '';
}

sub sc_stage_note {
    my ($client, $stage_key) = @_;
    my $label = $stage_key;
    for my $s (@SC_STAGES) { $label = $s->[1] if $s->[0] eq $stage_key; }
    return '<br><br><c "#AAAAAA">Your account — ' . $label . ': '
        . sc_stage_bits($client, $stage_key) . '</c>';
}

sub sc_owns {
    my ($client, $item_id) = @_;
    return 1 if $client->KeyRingCheck($item_id);
    return 1 if plugin::check_hasitem($client, $item_id);
    return 0;
}

sub sc_own_line {
    my ($client, $item_id) = @_;
    return sc_owns($client, $item_id)
        ? '<br><c "#00FF00">You already own this key.</c>'
        : '<br><c "#FFAA00">You do not own this key yet.</c>';
}

sub sc_key_list {
    my ($client) = @_;
    my @lines;
    for my $k (@SC_KEY_LIST) {
        push @lines, '• ' . sc_sl($k->[0], $k->[2]) . ' — '
            . (sc_owns($client, $k->[1]) ? '<c "#00FF00">already have it</c>' : '<c "#FFAA00">not yet</c>');
    }
    return join('<br>', @lines);
}

# ---------------------------------------------------------------------------
# Main menu, legend, overview
# ---------------------------------------------------------------------------
sub sc_main_menu {
    plugin::NPCTell(
        'I am the Spoiled Creature, keeper of the old roads before the planes. '
        . 'Ask for an age: ' . sc_sl('classic', 'Classic') . ' '
        . sc_sl('kunark', 'Kunark') . ' ' . sc_sl('velious', 'Velious') . ' '
        . sc_sl('luclin', 'Luclin') . '. Look-ups: '
        . sc_sl('keys at a glance', 'keys at a glance') . ', '
        . sc_sl('my path', 'my path') . ', '
        . sc_sl('how to read me', 'how to read me') . '.'
    );
}

sub sc_page_how {
    my $html = <<'SCPAGE';
<c "#FFD700">How to read me</c>
I keep the roads from Classic to Luclin. I only read: I never assign a task, hand out an item, set a flag or change a bucket.
Every /loc is in the client's own order — Y first, X second, Z third. A fixed NPC has an exact pin; "roams" marks the centre of a moving spawn, not a promise of the spot.
The four ages: {{classic|Classic}} for the road to Nagafen and Vox; {{kunark|Kunark}} for the Sebilis, Charasis and Veeshan's Peak keys and the hunt; {{velious|Velious}} for Sleeper's Key, the dragon-versus-giant war and the gear each side holds; {{luclin|Luclin}} for the Scepter of Shadows, the Arx Key and the Ssra keys.
Beyond Luclin: the Librarian of Lost Ages in the Plane of Knowledge carries the road from the Planes of Power onward. Ask her for "my progression".
Advice is labelled; numbers, names, drops and locs come from this server's live data.
SCPAGE
    sc_popup('How to read me', sc_links($html));
}

sub sc_page_keys {
    my ($client) = @_;
    my $html = <<'SCPAGE';
<c "#FFD700">The keys at a glance</c>
• {{seb key|Sebilis key}} — Trakanon Idol (20883); Emperor Ganak, Trakanon's Teeth. Gate: Trakanon's Teeth, /loc -1573.18, -4764.19, -474.25.
• {{howling stone|Howling Stone}} — Hand of Glory (17274); combine the four Charasis ground pieces in the Blood Encrusted Glove. Opens the Charasis wing doors.
• {{vp key|VP key}} — Key of Veeshan (20884); Emperor Ganak again. Gate: Skyfire Mountains, /loc 2812.89, 2978.84, 16.37.
• {{sleeper key|Sleeper's key}} — Sleeper's Key (27265); Jaled Dar's shade in Dragon Necropolis, or Nelef the Trader in Eastern Wastes. Gate: Eastern Wastes, /loc -7251.09, 12.82, 157.66.
• {{scepter of shadows|Scepter of Shadows}} — The Scepter of Shadows (22198); the Akheva Ruins chain. Gate: Umbral Plains, /loc -1912.31, -749.88, 150.
• {{arx key|Arx (Seru) key}} — Arx Key (3650); Elnerick Augustleaf in Katta Castellum, from four Praesertum shards. Click it for Arx Seru.
• {{ssra keys|Ssra keys}} — Zherozsh's Key, Zazuzh's Key and the Ring of the Shissar for the Emperor's room.
SCPAGE
    $html .= "\n\n<c \"#FFD700\">Your key ring (characters on this account)</c>\n" . sc_key_list($client);
    sc_popup('Keys at a glance', sc_links($html));
}

sub sc_page_path {
    my ($client) = @_;
    my $html = '<c "#FFD700">Your road so far</c>';
    for my $s (@SC_STAGES) {
        $html .= "\n" . $s->[1] . ' (' . $s->[0] . '): ' . sc_stage_bits($client, $s->[0]);
    }
    $html .= "\n\n<c \"#FFD700\">Keys you carry</c>\n" . sc_key_list($client);
    $html .= "\n\nStages are account-wide. Keys and zone flags are per character. Popups read only; nothing here changes your character.";
    sc_popup('My path', sc_links($html));
}

# ---------------------------------------------------------------------------
# Classic
# ---------------------------------------------------------------------------
sub sc_page_classic {
    my ($client) = @_;
    my $html = <<'SCPAGE';
<c "#FFD700">Classic — Nagafen and Vox</c>
The old world ends at two dragons. Both are level 55 with 32,000 hit points.
• Lord Nagafen — Nagafen's Lair, reached from Lavastorm Mountains. {{nagafen|Route and loc}}
• Lady Vox — Permafrost, reached from Everfrost Peaks. {{vox|Route and loc}}
Kill both to open the Ruins of Kunark for your account — see {{unlock kunark|unlock Kunark}}.
Before you go: {{classic prep|classic prep}}.
SCPAGE
    $html .= "\n" . sc_stage_note($client, 'RoK');
    sc_popup('Classic — Nagafen and Vox', sc_links($html));
}

sub sc_page_classic_prep {
    my ($client) = @_;
    my $html = <<'SCPAGE';
<c "#FFD700">Classic prep — suggestions, not rules</c>
• Level 50–60 is comfortable; Lord Nagafen and Lady Vox are both level 55 with 32,000 hit points.
• Bring a balanced group or small raid: a tank who can hold the dragon, a healer, a slower and steady damage.
• Fire resistance for Nagafen; cold resistance for Vox. Both are dragons — bring magic weapons.
• The way in is a crawl through the lair's guards and respawns; invisibility and levitation help where the geometry allows.
• Credit for opening Kunark is per account, not per character: both Lord Nagafen and Lady Vox must be recorded.
SCPAGE
    $html .= "\n" . sc_stage_note($client, 'RoK');
    sc_popup('Classic prep', sc_links($html));
}

sub sc_page_nagafen {
    my ($client) = @_;
    my $html = <<'SCPAGE';
<c "#FFD700">Lord Nagafen</c>
Route: Lavastorm Mountains → Nagafen's Lair. In Lavastorm the Nagafen's Lair zone line is at /loc 2260, 110, 15; you arrive in the Lair at /loc -413, -265, -112. Solusek's Eye also has ways down into the Lair.
Target: Lord Nagafen — level 55, 32,000 hp. Spawn /loc -1395, -871, 104.88. He is fixed deep in the Lair, not a roamer.
His kill records Lord Nagafen toward Ruins of Kunark.
SCPAGE
    $html .= "\n" . sc_stage_note($client, 'RoK');
    sc_popup('Lord Nagafen', sc_links($html));
}

sub sc_page_vox {
    my ($client) = @_;
    my $html = <<'SCPAGE';
<c "#FFD700">Lady Vox</c>
Route: Everfrost Peaks → Permafrost. The Permafrost entrance is at /loc 2020, -7048, -60; you arrive at /loc -60, 100, 4 inside, then follow the caverns down.
Target: Lady Vox — level 55, 32,000 hp. Spawn /loc 857, -262, 22. Fixed, not a roamer.
Her kill records Lady Vox toward Ruins of Kunark.
SCPAGE
    $html .= "\n" . sc_stage_note($client, 'RoK');
    sc_popup('Lady Vox', sc_links($html));
}

sub sc_page_unlock_kunark {
    my ($client) = @_;
    my $html = <<'SCPAGE';
<c "#FFD700">Unlocking Ruins of Kunark</c>
This server runs its own account-wide stage, Ruins of Kunark (RoK). It opens when both marks are recorded:
• Lord Nagafen — Nagafen's Lair. {{nagafen|Route and loc}}
• Lady Vox — Permafrost. {{vox|Route and loc}}
The mark is account-wide: any character on the account can earn it.
Explorer alternative: A Lost Iksar in the Bazaar takes four Legendary items instead — Elemental Binder, Djarn's Amethyst Ring, Crown of the Froglok Kings and Scalp of the Ghoul Lord — and flags the whole stage.
SCPAGE
    $html .= "\n" . sc_stage_note($client, 'RoK');
    sc_popup('Unlocking Ruins of Kunark', sc_links($html));
}

# ---------------------------------------------------------------------------
# Kunark
# ---------------------------------------------------------------------------
sub sc_page_kunark {
    my $html = <<'SCPAGE';
<c "#FFD700">Kunark — the keys and the hunt</c>
• {{seb key|Sebilis key}} — Trakanon Idol, the key to Old Sebilis.
• {{howling stone|Howling Stone}} — the Hand of Glory, master key of Charasis (Howling Stones).
• {{vp key|VP key}} — Key of Veeshan, the key to Veeshan's Peak.
• {{kunark hunting|Kunark hunting}} — camp route, level bands and gear stops.
• {{unlock velious|Unlock Velious}} — the four Kunark dragons that open Scars of Velious.
SCPAGE
    sc_popup('Kunark', sc_links($html));
}

sub sc_page_seb_key {
    my ($client) = @_;
    my $html = <<'SCPAGE';
<c "#FFD700">The Sebilis key — Trakanon Idol (20883)</c>
Go to Emperor Ganak in Trakanon's Teeth: /loc -3332, 2648, -372 (fixed).
Hand him BOTH:
• Medallion of the Kunzar (19951) — drops from froglok foragers, level 45, six spawns in Trakanon's Teeth; one at /loc -1997, 1198, -312.
• Medallion of the Nathsar (19952) — drops from froglok hunters, level 45, four spawns in Trakanon's Teeth; one at /loc -2027, -144, -324.
He returns Trakanon Idol (20883) and sets your Sebilis zone flag.
Door: the HOWLER in Trakanon's Teeth at /loc -1573.18, -4764.19, -474.25 opens for the Idol (inventory or keyring) and takes you into Old Sebilis.
SCPAGE
    $html .= sc_own_line($client, 20883);
    sc_popup('Sebilis key — Trakanon Idol', sc_links($html));
}

sub sc_page_howling_stone {
    my ($client) = @_;
    my $html = <<'SCPAGE';
<c "#FFD700">The Howling Stone — Hand of Glory (17274)</c>
Charasis, the Howling Stones, is entered from The Overthere at /loc 86.9, 1545.05, -713.87. On this server that gate has no key check.
Inside, the wing doors check the Hand of Glory. Assemble it from four ground spawns in Charasis:
• Blood Encrusted Glove (17751) — /loc 313, -567, 22 (the container)
• Dismembered Finger (20521) — /loc 331, 207, 4
• Mutilated Forearm (20522) — /loc -567, 152, 4
• Dismembered Thumb (20523) — /loc -143, 623, 22
Put the Finger, Forearm and Thumb in the Blood Encrusted Glove and combine → Hand of Glory (17274). Click any locked wing door in Charasis with it to open the door and add it to your keyring.
Classic side note: Dugroz in Swamp of No Hope (/loc -263, -1777, -9.25) still trades the Key to Charasis (20600) for a Xalgozian Fang (Xalgoz, Kaesora) + Jade Chokidai Prod (Chancellor of Di`Zok, Lake of Ill Omen). On this server the entry gate no longer demands it.
SCPAGE
    $html .= sc_own_line($client, 17274);
    sc_popup('The Howling Stone — Hand of Glory', sc_links($html));
}

sub sc_page_vp_key {
    my ($client) = @_;
    my $html = <<'SCPAGE';
<c "#FFD700">Veeshan's Peak — Key of Veeshan (20884)</c>
Emperor Ganak in Trakanon's Teeth (/loc -3332, 2648, -372) takes all four at once:
• Trakanon's Tooth (7276) — Trakanon, Old Sebilis, /loc -2133, -679, -131.38 (level 65).
• Medallion of the Obulus (19953) — assembled by Slixin Klex, Burning Wood, /loc -678, -1129, -560:
  – Bottom shard (19956): a pained soul, Trakanon's Teeth, /loc -1834, -4368, -353.
  – Middle shard (19957): a rotting skeleton, Dreadlands, /loc 2252, -5144, 301.
  – Top shard (19958): Ssolet Dnaas, Warsliks Wood, /loc 4014, 402, -209, for a Burnished Wooden Stave (drops in Chardok).
• Medallion of the Jarsath (19954) — assembled by Xiblin Fizzlebik, Timorous Deep, /loc -5778, 2943, 0.75:
  – Bottom shard (19959): a bloodgill marauder, Lake of Ill Omen, /loc -376, -56, -184.
  – Middle shard (19960): an ancient Jarsath, Firiona Vie, /loc -1189, -1591, 54.
  – Top shard (19961): ground spawn, Swamp of No Hope, /loc 50, 2935, 0.
• Medallion of the Kylong (19955) — assembled by Professor Akabao, Lake of Ill Omen, /loc -2540, -2996, 119:
  – Bottom shard (19962): ground spawn, Kaesora, /loc 57, -444, -73.
  – Middle shard (19963): Verix Kylox's remains, Karnor's Castle, /loc 114, -631, -43.
  – Top shard (19964): Niblek, Chardok, /loc -107, 506, -290, for a Ruby + Black Sapphire.
He returns Key of Veeshan (20884). The Peak gate is in Skyfire Mountains at /loc 2812.89, 2978.84, 16.37 — click it with the key (the SoV stage also unlocks it).
SCPAGE
    $html .= sc_own_line($client, 20884);
    sc_popup('Veeshan\'s Peak — Key of Veeshan', sc_links($html));
}

sub sc_page_kunark_hunting {
    my $html = <<'SCPAGE';
<c "#FFD700">Hunting Kunark — a route</c>
Field advice, not a rule:
• 1–20: Field of Bone and Kurn's Tower.
• 20–40: Lake of Ill Omen, Warsliks Wood; Frontier Mountains and the goblin mines of Nurga and Droga.
• 40–55: Dreadlands and Karnor's Castle; City of Mist, Kaesora, Chardok and the Howling Stones.
• 55–65: Old Sebilis (Trakanon at /loc -2133, -679, -131.38). Veeshan's Peak is 60+ and raid-serious.
Gear stops that also pay key pieces:
• Howling Stones: the Hand of Glory pieces are ground spawns in the four wings; a 50–60 dungeon ({{howling stone}}).
• Old Sebilis: named drop the class armor and Trakanon; froglok foragers and hunters in Trakanon's Teeth carry the Sebilis medallions ({{seb key}}).
• Chardok: Niblek wants a Ruby + Black Sapphire for a medallion shard; Burnished Wooden Staves drop here for Ssolet Dnaas ({{vp key}}).
• Veeshan's Peak: the Key of Veeshan is the reward for the whole medallion run ({{vp key}}).
SCPAGE
    sc_popup('Hunting Kunark', sc_links($html));
}

sub sc_page_unlock_velious {
    my ($client) = @_;
    my $html = <<'SCPAGE';
<c "#FFD700">Unlocking Scars of Velious</c>
This server's account-wide Scars of Velious stage (SoV) opens when these four are dead:
• Trakanon — Old Sebilis, /loc -2133, -679, -131.38 (level 65).
• Gorenaire — Dreadlands, /loc 485, 3876, 679.3 (level 60).
• Severilous — Emerald Jungle, /loc 3397.88, 2376.63, -37.5 (level 60).
• Talendor — Skyfire Mountains, /loc 3288, 1825, -127.5 (level 60).
Explorer alternative: Coldain Messenger in the Bazaar takes Mask of Secrets, Sebilite Scale Mask, Helot Skull Helm and Helm of Rile (all Legendary) instead.
SCPAGE
    $html .= "\n" . sc_stage_note($client, 'SoV');
    sc_popup('Unlocking Scars of Velious', sc_links($html));
}

# ---------------------------------------------------------------------------
# Velious
# ---------------------------------------------------------------------------
sub sc_page_velious {
    my $html = <<'SCPAGE';
<c "#FFD700">Velious — ice, dragons, giants</c>
• {{sleeper key|Sleeper's key}} — how to get into Sleeper's Tomb, and its gate.
• {{dragons vs giants|Dragons vs giants}} — how the three-way faction war works.
• {{velious gear|Velious gear}} — what to farm on each side: the giants (Avatar of War's Ring of Destruction), the dragons (Yelinak), and Dain.
• {{unlock luclin|Unlock Luclin}} — the five Velious kills that open Shadows of Luclin.
SCPAGE
    sc_popup('Velious', sc_links($html));
}

sub sc_page_sleeper_key {
    my ($client) = @_;
    my $html = <<'SCPAGE';
<c "#FFD700">Sleeper's Key (27265) and the tomb gate</c>
Two NPCs give Sleeper's Key; either takes ONE qualifying item:
1) Jaled Dar's shade — Dragon Necropolis, /loc 1587, -119, 45. Any ONE talisman:
• Klandicar's Talisman — Klandicar, West Wastes, /loc -2775, -233, -280.63 (level 70).
• Sontalak's Talisman — Sontalak, West Wastes, /loc 786, 701, -186.75 (level 70).
• Zlandicar's Talisman — Zlandicar, Dragon Necropolis, /loc -269, -291, -235.5 (level 70).
• Lendiniara's Talisman — #Lendiniara the Keeper, Temple of Veeshan, /loc -1070, 1135, -119.88 (level 66).
• Yelinak's Talisman — Lord Yelinak, Skyshrine, /loc 2645, 1977, -146.13 (level 70).
• Shard of Hsagra's Talisman — Velketor the Sorcerer, Velketor's Labyrinth, /loc 178, 135, -53.38; The Statue of Rallos Zek, Kael Drakkel, /loc 2762, 1379, -54.25; Derakor the Vindicator, Kael Drakkel, /loc 1937, 1379, -21.13; or King Tormax, Kael Drakkel, /loc -1521, 1700, -180.38.
2) Nelef the Trader — Eastern Wastes, /loc -7456, 77, 159.5. Any ONE of: Essence Blade, Essence Lens, Essence Mace, Essence Pearl, Essence Ring, or Prismatic Dragon Scale (27329).
Where the essences come from: Melalafen in West Wastes (/loc -692, -158.4, -7.1) takes Prismatic Dragon Scale + Sleeper's Key and gives Essence Lens; handing an essence back to him cycles Lens → Mace → Blade → Pearl → Ring → Lens. Inside the Tomb, the scale drops from #Master of the Guard, #The Progenitor and #The Final Arbiter. Loop: use the key, loot a scale, trade it with Melalafen for an essence, take that to Nelef for a fresh key.
The gate: Eastern Wastes, /loc -7251.09, 12.82, 157.66 — click the shrine globe with the key (inventory or keyring) to enter Sleeper's Tomb.
SCPAGE
    $html .= sc_own_line($client, 27265);
    sc_popup("Sleeper's Key", sc_links($html));
}

sub sc_page_dragons_vs_giants {
    my $html = <<'SCPAGE';
<c "#FFD700">Dragons vs giants — the Velious faction war</c>
Three powers hold Velious. The dragons are the Claws of Veeshan (faction 430) under Lord Yelinak (436), their court is Skyshrine. The giants are the Kromzek (448) and Kromrif (419) under King Tormax (429), their city is Kael Drakkel. The Coldain (406) under Dain Frostreaver IV (405) hold Thurgadin. Quests, merchants and guards in each city check that side's faction.
Killing one side raises the other — the ledger is a see-saw:
• A Kromrif giant (Kromrif50 profile): Kromrif -50, Kromzek -12, Coldain +25, Claws of Veeshan +5.
• A Kromzek giant (Kromzek50 profile): Kromzek -50, Kromrif -12, King Tormax -12, Claws of Veeshan +25.
• A Claws of Veeshan dragon (ClawsofVeeshan10 profile): Claws of Veeshan -10, Yelinak -2, Kromzek +5.
• A Coldain guard (coldain_guards): Coldain -20, Dain Frostreaver IV -5, Kromrif +10, Kromzek +2.
So giant-farming builds Claws of Veeshan (and Coldain) — your way into Skyshrine; dragon-farming builds Kromzek — your way back into Kael. Killing Coldain builds the giants; killing giants builds the Coldain.
You cannot keep both at their best at once, but the hits are repeatable: farm one side, spend the faction on that side's quests and merchants, then swing the see-saw the other way. Raids do both in a cycle. The rewards for doing so are on {{velious gear|Velious gear}}; the capstone key is {{sleeper key|Sleeper's Key}}.
SCPAGE
    sc_popup('Dragons vs giants', sc_links($html));
}

sub sc_page_velious_gear {
    my $html = <<'SCPAGE';
<c "#FFD700">Velious gear — giants, dragons and Dain</c>
GIANTS — Kael Drakkel
• The Avatar of War event: kill The Statue of Rallos Zek, Kael Drakkel, /loc 2762, 1379, -54.25. #The Idol of Rallos Zek then spawns at /loc 1300, 1289, -90; kill it and The Avatar of War (level 70, 900,000 hp) appears at /loc 1058, 1292, -95.
• His loot table (10% each): Ring of Destruction (the "Avatar of War ring"), Blade of Carnage, Helmet of Rallos Zek, War Bow of Rallos Zek, Flayed Barbarian Skin Leggings, Flayed Barbarian Hide Mask.
• King Tormax — Kael Drakkel, /loc -1521, 1700, -180.38 (level 70, 452,000 hp). Drops King Tormax's Head (30516) and giant gear such as the Crown of the Kromzek Kings, Axe of the Kromzek Kings and Horn of Hsagra. He takes Yelinak's Head → Gauntlets of Dragon Slaying (25857), and Dain Frostreaver's Head → Belt of Dwarf Slaying (25858).
DRAGONS — Skyshrine and the Temple of Veeshan
• Lord Yelinak — Skyshrine, /loc 2645, 1977, -146.13 (level 70, 297,000 hp). Drops Yelinak's Head (24984), Yelinak's Talisman (27266), the Dragon's Eye Sage Ring, Mask of the Dragon Slayer and more dragon gear.
• Yelinak's quest chain (he must con at least amiable): hand him King Tormax's Head → Clawed Griffin Sword (29647); hand the sword back → White Dragonscale Boots (29645); the boots → White Dragon Helm (29648); the helm → Clawed Griffin Sword again.
• Yelinak's Head is the giant-side key: hand it to King Tormax for Gauntlets of Dragon Slaying.
• Temple of Veeshan is the high-end dragon raid: Dozekar the Cursed, #Lendiniara the Keeper, and the dragons whose talismans open Sleeper's Tomb.
COLDAIN — THURGADIN
• Dain Frostreaver IV is in Thurgadin Keep (thurgadinb) at /loc 690, 4, 68.38 (level 70, 352,000 hp).
• He takes King Tormax's Head (30516) → Tri-Plated Golden Hackle Hammer (30502).
• Coldain ring line at Dain: hand him the Box of the Guilty + Velium Coldain Insignia Ring (30164) → Coldain Hero's Insignia Ring (30369) and the Dirk of the Dain (1465). Show Dain the Dirk to continue to the final ring.
• His own drops include Frostreaver, Aegis of Ice, Frostreaver's Embroidered Cloak, Ring of Winter and Frostreaver's Velium Crown. Killing him yields Dain Frostreaver's Head (30501), which King Tormax buys for the Belt of Dwarf Slaying.
The faction levers are on {{dragons vs giants|Dragons vs giants}}.
SCPAGE
    sc_popup('Velious gear', sc_links($html));
}

sub sc_page_unlock_luclin {
    my ($client) = @_;
    my $html = <<'SCPAGE';
<c "#FFD700">Unlocking Shadows of Luclin</c>
This server's account-wide Shadows of Luclin stage (SoL) opens when these five are dead:
• Klandicar — West Wastes, /loc -2775, -233, -280.63 (level 70).
• Zlandicar — Dragon Necropolis, /loc -269, -291, -235.5 (level 70).
• Wuoshi — Wakening Land, /loc -2924, -3049, 43.38 (level 64).
• Dozekar the Cursed — Temple of Veeshan, /loc -1080, -1281, -15.5 (level 66).
• Kelorek`Dar — Cobalt Scar, /loc 176, -918, -50 (level 65).
Explorer alternative: A Knight of Luclin in the Bazaar takes Stronghorn's Horn, Shackle of Auctoritias, Sword of Pain and Siren Hair Earring (all Legendary) instead.
SCPAGE
    $html .= "\n" . sc_stage_note($client, 'SoL');
    sc_popup('Unlocking Shadows of Luclin', sc_links($html));
}

# ---------------------------------------------------------------------------
# Luclin
# ---------------------------------------------------------------------------
sub sc_page_luclin {
    my $html = <<'SCPAGE';
<c "#FFD700">Luclin — the Shattered Lands</c>
• {{scepter of shadows|Scepter of Shadows}} — the whole Vex Thal key chain, from the Sacrificed Remains to the gate.
• {{arx key|Arx (Seru) key}} — the Arx Key from the four Praesertum shards.
• {{ssra keys|Ssra keys}} — Zherozsh's Key, Zazuzh's Key, the Ring of the Shissar and the Taskmaster's Pouch.
• {{luclin hunting|Luclin hunting}} — camps and the shard farms.
• {{unlock pop|Unlock the Planes of Power}} — the five Luclin capstone kills that open PoP.
SCPAGE
    sc_popup('Luclin', sc_links($html));
}

sub sc_page_scepter {
    my ($client) = @_;
    my $html = <<'SCPAGE';
<c "#FFD700">The Scepter of Shadows (22198) — the Vex Thal key</c>
One chain, seven steps. Every /loc is Y, X, Z.
1) AKHEVA RUINS — Sacrificed Remains
Kill Sacrificed Remains in Akheva Ruins. There are four spawns: /loc 508, -496, -13 · 514, -511, -13 · 525, -508, -13 · 527, -497, -13. Each death is a 10% roll for #A Shimmering Presence (invisible) on the same spot. Hail it and follow "memories" → "great temple" → "ornate robes" if you want the story.
2) GIVE IT A Summoned: Wisp Stone (10294)
Hand the stone to #A Shimmering Presence. It is the Magician spell Summon Wisp (level 3; scroll: Spell: Summon Wisp, 15321) and it is NO-RENT — have the mage with you, or get the stone right before the hand-in. The presence vanishes and #The Spirit of Akelha`Ra (level 65) appears where it stood.
3) GIVE HER AN Essence Emerald (9963)
Hail the Spirit, then hand her the Essence Emerald → she gives Shadowed Scepter Frame (17323). Essence Emerald is made by a Necromancer's Sacrifice (level 51 spell) and is NO-DROP and NO-RENT: bring a necromancer.
4) THE TEN LUCID SHARDS (all NO-DROP)
Each identifies under its own name — farm these:
• Kel (22185) — The Grey: a sun revenant (55). Anchor /loc 1519, 1338, -18.
• Dat (22186) — Fungus Grove: Shik`nar warriors and Royal Guards (60). Anchor /loc 1235, 1310, -458.
• Set (22187) — Scarlet Desert: a sun revenant / a sun reaver (35–45). Anchor /loc -1661, -1664, -40.
• Raf (22188) — The Deep: thought leeches / thought horrors; an elder thought horror (61–62). Anchor /loc -893, 2303, -59.
• Vin (22189) — Ssraeshza Temple: A Soriz Corpse, A Poxed Soriz and A Soriz Drudge (51–55). Anchor /loc -968, -168, -255.
• Dax (22190) — Akheva Ruins: Shaded Stones (50), Xi Xaui (57), A Rubble Rouser (58). Anchor /loc 65, 347, 9.
• Lor (22191) — Dawnshroud Peaks: a Rockhopper (37–45) and the Sambata tribal workers, gatherers and hunters. Anchor /loc 1108, -1963, 36.
• Tak (22192) — Maiden's Eye: the Goranga camps — gatherers, scouts, #a goranga battlemaster / forager / prophet / savant. Anchor /loc 1400, 1300, -117.
• Ved (22193) — Acrylia Caverns: a Grimling Prison Guard (51–53), a Sanctum Bloodguard (51–55). Anchor /loc -7, 482, -12.
• Kelara (22194) — Katta Castellum centurions (e.g. Centurion Balk) and Sanctus Seru's Intervallum Guards / Legionnaires. Anchor /loc -71, -1919, 32.
5) COMBINE THE FRAME AND ALL TEN SHARDS
Put all ten Lucid Shards in the Shadowed Scepter Frame (the frame is the container) and combine → Unadorned Scepter of Shadows (17324).
6) THE LAST TWO PIECES
• Planes Rift (9410) — 100% from a shissar wraith in Ssraeshza Temple. Five wraiths spawn when Emperor Ssraeshza dies: /loc -326, 877, 408 · -293, 953, 404 · -356, 953, 404 · -360, 773, 403 · -289, 770, 403. (You need the Ring of the Shissar to reach him — see {{ssra keys|Ssra keys}}.)
• Glowing Orb of Luclinite (22196) — drops from many Luclin bosses. Verified bearers: The Va`Dyn (Akheva Ruins, /loc 66, 541, 15); The Itraer Vius (Akheva Ruins, /loc -417, -497, -23); The Insanity Crawler (Akheva Ruins, /loc -1406.5, -1163.6, 12.2); Thought Horror Overfiend (The Deep, /loc -1047, 2337, -61); Xerkizh the Creator (Ssraeshza Temple, /loc 252, 256, 265); High Priest of Ssraeshza (Ssraeshza Temple, /loc 393, 77, 263); Grieg Veneficus (Grieg's End, /loc 503, 2340, 161); and Lord Inquisitor Seru (Sanctus Seru, /loc -433, -231, 202).
7) COMBINE AND USE
Put the Planes Rift and the Glowing Orb of Luclinite in the Unadorned Scepter of Shadows and combine → The Scepter of Shadows (22198).
Vex Thal gate: Umbral Plains, /loc -1912.31, -749.88, 150 — click the doorway with the Scepter. The first click keys it to your keyring.
SCPAGE
    $html .= sc_own_line($client, 22198);
    sc_popup('The Scepter of Shadows', sc_links($html));
}

sub sc_page_ssra_keys {
    my $html = <<'SCPAGE';
<c "#FFD700">Ssraeshza Temple — the keys to the Emperor</c>
Three keyed doors stand between you and Emperor Ssraeshza (all in Ssraeshza Temple):
• Zherozsh's Key (19710) — drops from #Commander Zherozsh (level 58), who roams the temple. Opens the door at /loc -46.78, 74.79, 128.8.
• Zazuzh's Key (19711) — drops from #Commander Zazuzh (level 56), who roams the temple. Opens the door at /loc 220.98, 527.5, 129.
• The Ring of the Shissar (19719) — the Emperor's chamber key. The door is at /loc -881.48, 234.87, 279; clicking it with the ring teleports you to the Emperor's room at /loc -324, 620, 405. The first click adds the ring to your keyring. The room also has a proximity check that throws anyone without the ring back to the zone-in.
HOW TO MAKE THE RING OF THE SHISSAR — put these four in the Taskmaster's Pouch (17118) (the pouch is the container) and combine:
• Taskmaster's Pouch (17118) — drops from the temple's taskmasters (all level 60): Taskmaster Keuzozh /loc -486, 138, -244 (100%); Kavamezh /loc -484, -137, -244; Mikazha /loc -484, 377, -244; Zerumaz /loc -485, 599, -244; Zhe`Vozh /loc 486, -127, -255; Vezhkah /loc 305, 261, -255; Revan`Kezh /loc 483, 660, -255.
• Zazuzh's Idol (19716) — #Commander Zazuzh.
• Zherozsh's Ring (19717) — #Commander Zherozsh.
• Ssraeshzian Insignia (19718) — General Kizuhx or Arbiter Korazhk.
Emperor Ssraeshza (level 66) waits past the ring door. His death spawns five shissar wraiths — the source of the Planes Rift for the {{scepter of shadows|Scepter of Shadows}}.
SCPAGE
    sc_popup('Ssra keys — Ring of the Shissar', sc_links($html));
}

sub sc_page_arx_key {
    my ($client) = @_;
    my $html = <<'SCPAGE';
<c "#FFD700">The Arx Key — the Seru key (3650)</c>
Four Praesertum leaders stand in Sanctus Seru. Kill each for its shard (each drops its shard at 100%):
• #Praesertum Bikun — /loc -1, 240, 158.38 → Shard of the Shoulder (29881).
• #Praesertum Rhugol — /loc 1, -697, 158.38 → Shard of the Eye (29882).
• #Praesertum Vantorus — /loc -869, 206, 157.75 → Shard of the Hand (29883).
• #Praesertum Matpa — /loc -842, -674, 155.88 → Shard of the Heart (29884).
Take all four shards to Elnerick Augustleaf in Katta Castellum: /loc 136, 160, 3.75.
He combines them into The Arx Key (3650) and gives you the Seal of Katta (7096) as well. If you already carry or keyring the Arx Key he only hands back the Seal.
Click the Arx Key (Arx Foris) to enter Arx Seru — Lord Inquisitor Seru (level 66) waits at /loc -433, -231, 202.38.
The quest contact is Lcea Katta in Katta Castellum, /loc -202, -72, 69.75. Her "Arx Key" dialogue opens once you have finished the earring of veracity line; only then does she hand you the jewel box. Elnerick's shard turn-in does not require that earring.
SCPAGE
    $html .= sc_own_line($client, 3650);
    sc_popup('The Arx Key', sc_links($html));
}

sub sc_page_luclin_hunting {
    my $html = <<'SCPAGE';
<c "#FFD700">Hunting Luclin — where to go</c>
Field advice, not a rule:
• 1–20: Shadeweaver's Thicket, Paludal Caverns, Hollowshade Moor.
• 20–35: Paludal Caverns, Hollowshade Moor, Dawnshroud Peaks.
• 35–50: The Grey, Scarlet Desert, Dawnshroud Peaks, Maiden's Eye.
• 50–60: Fungus Grove, The Deep, Grieg's End, Acrylia Caverns, Ssraeshza Temple, Akheva Ruins, Umbral Plains.
• 60+: Vex Thal (needs {{scepter of shadows|Scepter of Shadows}}), Sanctus Seru and Katta Castellum.
The ten Lucid Shards on the Scepter page are a tour of Luclin's camps — every one names a zone and a /loc.
SCPAGE
    sc_popup('Hunting Luclin', sc_links($html));
}

sub sc_page_unlock_pop {
    my ($client) = @_;
    my $html = <<'SCPAGE';
<c "#FFD700">Opening the Planes of Power</c>
This server's Shadows of Luclin stage (SoL) opens when these five are dead (account-wide):
• Thought Horror Overfiend — The Deep, /loc -1047, 2337, -61.4 (level 63).
• The Insanity Crawler — Akheva Ruins, /loc -1406.5, -1163.6, 12.2 (level 63).
• Grieg Veneficus — Grieg's End, /loc 503, 2340, 161 (level 65).
• Xerkizh the Creator — Ssraeshza Temple, /loc 252, 256, 264.5 (level 66).
• Emperor Ssraeshza — Ssraeshza Temple, past the Ring of the Shissar door ({{ssra keys|Ssra keys}}), level 66.
Explorer alternative: A Planar Projection in the Bazaar takes the four Legendary collectibles and flags all five.
Onward: the Librarian of Lost Ages in the Plane of Knowledge is the spoiler guide for the Planes of Power and every later age. Ask her for "my progression".
SCPAGE
    $html .= "\n" . sc_stage_note($client, 'SoL');
    sc_popup('Opening the Planes of Power', sc_links($html));
}

# ---------------------------------------------------------------------------
# Routes
# ---------------------------------------------------------------------------
sub sc_page_classic_route {
    my $html = <<'SCPAGE';
<c "#FFD700">Classic routes — Nagafen and Vox</c>
NAGAFEN:
Lavastorm Mountains → Nagafen's Lair. In Lavastorm the Nagafen's Lair zone line is at /loc 2260, 110, 15; arrival in the Lair is /loc -413, -265, -112. Lord Nagafen stands at /loc -1395, -871, 104.88 (level 55, 32,000 hp).
VOX:
Everfrost Peaks → Permafrost. The Permafrost entrance is at /loc 2020, -7048, -60; arrival inside is /loc -60, 100, 4. Lady Vox stands at /loc 857, -262, 22 (level 55, 32,000 hp).
Both kills are recorded together for Ruins of Kunark — see {{unlock kunark|Unlock Kunark}}.
SCPAGE
    sc_popup('Classic routes', sc_links($html));
}

# ---------------------------------------------------------------------------
# EVENT_SAY
# ---------------------------------------------------------------------------
sub EVENT_SAY {
    my $t = lc($text // '');
    $t =~ s/^\s+|\s+$//g;
    $t =~ s/[.!?]+$//;
    $t =~ s/\s+/ /g;

    if ($t =~ /^(?:hail|hi|hello|greetings|hey)\b/) {
        sc_main_menu();
        return;
    }

    my %alias = (
        'path' => 'my path', 'status' => 'my path', 'progress' => 'my path', 'my progression' => 'my path',
        'keys' => 'keys at a glance', 'key list' => 'keys at a glance', 'all keys' => 'keys at a glance',
        'how to read' => 'how to read me', 'help' => 'how to read me', 'rules' => 'how to read me', 'about' => 'how to read me',
        'prep' => 'classic prep', 'prepare' => 'classic prep', 'how to prepare' => 'classic prep',
        'naggy' => 'nagafen', 'lord nagafen' => 'nagafen',
        'lady vox' => 'vox',
        'classic route' => 'classic route', 'classic routes' => 'classic route', 'routes' => 'classic route', 'travel' => 'classic route',
        'ruins of kunark' => 'unlock kunark', 'rok' => 'unlock kunark',
        'seb' => 'seb key', 'sebilis' => 'seb key', 'sebilis key' => 'seb key',
        'howling stones' => 'howling stone', 'charasis' => 'howling stone', 'hand of glory' => 'howling stone',
        'vp' => 'vp key', 'veeshan key' => 'vp key', 'veeshan peak key' => 'vp key', 'veeshans peak key' => 'vp key',
        "veeshan's peak key" => 'vp key', 'key of veeshan' => 'vp key',
        'hunt kunark' => 'kunark hunting', 'kunark hunt' => 'kunark hunting', 'kunark gear' => 'kunark hunting',
        'scars of velious' => 'unlock velious', 'sov' => 'unlock velious',
        'sleepers key' => 'sleeper key', "sleeper's key" => 'sleeper key', 'sleepers tomb key' => 'sleeper key',
        "sleeper's tomb key" => 'sleeper key', 'sleeper' => 'sleeper key',
        'dragon vs giant' => 'dragons vs giants', 'dragons v giants' => 'dragons vs giants',
        'dragon v giant' => 'dragons vs giants', 'dragons and giants' => 'dragons vs giants',
        'faction' => 'dragons vs giants', 'factions' => 'dragons vs giants', 'faction war' => 'dragons vs giants',
        'velious raids' => 'velious gear', 'velious loot' => 'velious gear', 'giant gear' => 'velious gear',
        'dragon gear' => 'velious gear', 'avatar of war' => 'velious gear', 'avatar ring' => 'velious gear',
        'yelinak' => 'velious gear', 'dain' => 'velious gear', 'ring of destruction' => 'velious gear',
        'shadows of luclin' => 'unlock luclin', 'sol' => 'unlock luclin',
        'scepter' => 'scepter of shadows', 'scepter of shadow' => 'scepter of shadows',
        'vex thal key' => 'scepter of shadows', 'vexthal key' => 'scepter of shadows', 'vt key' => 'scepter of shadows',
        'scepter key' => 'scepter of shadows',
        'arx' => 'arx key', 'seru key' => 'arx key', 'seru' => 'arx key', 'arx seru' => 'arx key',
        'ssra key' => 'ssra keys', 'ssra' => 'ssra keys', 'ring of the shissar' => 'ssra keys',
        'ring of shissar' => 'ssra keys', 'taskmaster pouch' => 'ssra keys', "taskmaster's pouch" => 'ssra keys',
        'hunt luclin' => 'luclin hunting', 'luclin hunt' => 'luclin hunting', 'luclin gear' => 'luclin hunting',
        'unlock pop' => 'unlock pop', 'pop' => 'unlock pop', 'planes of power' => 'unlock pop',
        'unlock planes of power' => 'unlock pop',
    );

    my %route = (
        'classic'                => \&sc_page_classic,
        'classic prep'           => \&sc_page_classic_prep,
        'classic route'          => \&sc_page_classic_route,
        'nagafen'                => \&sc_page_nagafen,
        'vox'                    => \&sc_page_vox,
        'unlock kunark'          => \&sc_page_unlock_kunark,
        'kunark'                 => \&sc_page_kunark,
        'seb key'                => \&sc_page_seb_key,
        'howling stone'          => \&sc_page_howling_stone,
        'vp key'                 => \&sc_page_vp_key,
        'kunark hunting'         => \&sc_page_kunark_hunting,
        'unlock velious'         => \&sc_page_unlock_velious,
        'velious'                => \&sc_page_velious,
        'sleeper key'            => \&sc_page_sleeper_key,
        'dragons vs giants'      => \&sc_page_dragons_vs_giants,
        'velious gear'           => \&sc_page_velious_gear,
        'unlock luclin'          => \&sc_page_unlock_luclin,
        'luclin'                 => \&sc_page_luclin,
        'scepter of shadows'     => \&sc_page_scepter,
        'ssra keys'              => \&sc_page_ssra_keys,
        'arx key'                => \&sc_page_arx_key,
        'luclin hunting'         => \&sc_page_luclin_hunting,
        'unlock pop'             => \&sc_page_unlock_pop,
        'keys at a glance'       => \&sc_page_keys,
        'my path'                => \&sc_page_path,
        'how to read me'         => \&sc_page_how,
    );

    my $key = exists $alias{$t} ? $alias{$t} : $t;
    if (exists $route{$key}) {
        $route{$key}->($client);
        return;
    }
    sc_main_menu();
}

sub EVENT_ITEM {
    plugin::return_items(\%itemcount);
}

return 1;
