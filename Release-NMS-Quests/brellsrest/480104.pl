# Ported from Russianranger/Triptych-Triumvirate fork fix F149
# (Release-NMS-Quests/brellsrest/480104.pl, rr/main tip d3b4e7162).
# Holdegar Bairdun (480104). F149: opens Trade-In Gems, the Rank II spells of Underfoot
# (levels 83 to 85). All 57 gems drop in the Underfoot zones, but nobody took them.
# The scroll or tome is always the gem's item id plus 6000.

my @GEMS = (
    113468, 113474, 113477, 113486, 113492, 113504, 113507, 113519, 113528, 113532, 113535,
    113538, 113541, 113556, 113562, 113565, 113571, 113574, 113577, 113580, 113586, 113595,
    113598, 113604, 113607, 113610, 113613, 113622, 113625, 113634, 113641, 113650, 113659,
    113662, 113665, 113668, 113671, 113677, 113680, 113683, 113686, 113689, 113692, 113695,
    113698, 113701, 113704, 113707, 113710, 113713, 113716, 113719, 113722, 113725, 113728,
    113731, 113734,
);

sub EVENT_SAY {
    if ($text =~ /hail/i) {
        quest::say("Brell's own children hid their lore in gemstones before the sickness took them, $name. The beasts below swallow the stones, bright things that they are. If you cut a Trade-In Gem out of one, hand it to me and I will write down the spell inside it. The gem's name tells you which.");
    }
}

sub EVENT_ITEM {
    my $opened = 0;
    foreach my $gem (@GEMS) {
        next unless $itemcount{$gem};
        # One at a time, so a stack of gems becomes as many scrolls.
        while (plugin::check_handin(\%itemcount, $gem => 1)) {
            $client->SummonItem($gem + 6000);
            $opened++;
        }
    }
    quest::say("There. The words were still warm. Learn them well, $name.") if $opened;
    plugin::return_items(\%itemcount);
}
