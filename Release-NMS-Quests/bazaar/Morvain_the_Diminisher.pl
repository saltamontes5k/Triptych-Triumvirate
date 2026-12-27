# Morvain the Diminisher - Item Tier Downgrade NPC (Bazaar)
# Adapted for Triptych/EQS from Ascendant-Server
#   (server/quests/bazaar/Morvain_the_Diminisher.pl).
#
# Strips an Enchanted or Legendary item back to its base form using the EQS
# tier layout from plugins/NMS_item_utils.pl:
#     Enchanted (+1,000,000) or Legendary (+2,000,000) -> base (<1,000,000)
# Refuses if the player already owns the base item (lore conflict) or if no
# base-form item exists in the DB.

use strict;
use warnings;

our ($npc, $client, $text, %itemcount, $item1_inst, $item2_inst, $item3_inst, $item4_inst);

my $TIER_1_OFFSET   = 1000000;
my $TIER_2_OFFSET   = 2000000;
my $TIER_MAX_OFFSET = 3000000;

sub get_item_tier_info {
    my ($item_id) = @_;
    return (0, $item_id) if $item_id < $TIER_1_OFFSET;
    return (2, $item_id - $TIER_2_OFFSET) if $item_id >= $TIER_2_OFFSET && $item_id < $TIER_MAX_OFFSET;
    return (1, $item_id - $TIER_1_OFFSET) if $item_id >= $TIER_1_OFFSET && $item_id < $TIER_2_OFFSET;
    return (-1, $item_id);
}

# Fork fix (FORK_FIXES.md F15): Client::CheckLoreConflict is not exported to
# Perl, so calling it killed EVENT_ITEM and every downgrade failed. This mirrors
# it (inventory.cpp), and it is the only check SummonItem makes before creating
# an existing, unaugmented item, so a summon that passes it cannot be refused.
# Only lore items conflict. Lore group -1 means "this exact item"; any other
# group means "any item in that group". Equipped, carried, cursor and bank items
# count, and so do augments in their sockets; the shared bank does not.
sub _lore_conflict {
    my ($c, $item_id) = @_;
    return 0 unless quest::getitemstat($item_id, "loreflag");
    my $group = quest::getitemstat($item_id, "loregroup");
    return 0 if $group == 0;
    my $conflicts = sub {
        my $id = shift;
        return 0 unless $id && $id > 0;
        return $group == -1 ? $id == $item_id : quest::getitemstat($id, "loregroup") == $group;
    };
    my @slots = (
        quest::getinventoryslotid("possessions.begin")..quest::getinventoryslotid("possessions.end"),
        quest::getinventoryslotid("generalbags.begin")..quest::getinventoryslotid("generalbags.end"),
        quest::getinventoryslotid("bank.begin")..quest::getinventoryslotid("bank.end"),
        quest::getinventoryslotid("bankbags.begin")..quest::getinventoryslotid("bankbags.end"),
        quest::getinventoryslotid("cursor"),
        quest::getinventoryslotid("cursorbag.begin")..quest::getinventoryslotid("cursorbag.end"),
    );
    my @sockets = (quest::getinventoryslotid("augsocket.begin")..quest::getinventoryslotid("augsocket.end"));
    foreach my $slot (@slots) {
        next unless $c->GetItemAt($slot);
        return 1 if $conflicts->($c->GetItemIDAt($slot));
        foreach my $socket (@sockets) {
            return 1 if $c->GetAugmentAt($slot, $socket) && $conflicts->($c->GetAugmentIDAt($slot, $socket));
        }
    }
    return 0;
}

sub EVENT_SAY {
    if ($text =~ /hail/i) {
        plugin::Whisper(
            "I am Morvain the Diminisher. Hand me an Enchanted or Legendary item and I will strip it back to its base form.\n" .
            "If restoring it would create a lore conflict, I will refuse and return it."
        );
    }
}

sub EVENT_ITEM {
    # Exactly one item: one trade slot, and not a stack. Anything refused here is
    # handed back by the server untouched (charges, augments and binding intact).
    my @insts = grep { $_ } ($item1_inst, $item2_inst, $item3_inst, $item4_inst);
    if (scalar(@insts) != 1 || ($insts[0]->IsStackable() && $insts[0]->GetCharges() > 1)) {
        plugin::Whisper("One item at a time.");
        return;
    }

    my $inst = $insts[0];
    my $item_id = $inst->GetID();
    my ($tier, $base_id) = get_item_tier_info($item_id);

    if ($tier <= 0) {
        plugin::Whisper("That item has no tiered ascendance for me to remove.");
        return;
    }

    # Fork fix (FORK_FIXES.md F15, second pass): quest::getitemname never
    # returns an empty name (a missing item comes back as "INVALID ITEM ID IN
    # GETITEMNAME"), so it cannot tell that the base form is missing. The id
    # stat of an item that does not exist is 0, so the base form must report
    # its own id (2176017, for one, has no base item 176017).
    unless ($base_id > 0 && quest::getitemstat($base_id, "id") == $base_id) {
        plugin::Whisper("I cannot find the original form of this item. I will not risk destroying it.");
        return;
    }

    if ($inst->IsAugmented()) {
        plugin::Whisper("Remove its augments first. They would be lost along with the ascendance.");
        return;
    }

    if (_lore_conflict($client, $base_id)) {
        plugin::Whisper("I will not do this. You already possess the base item and this would create a lore problem.");
        return;
    }

    # Take exactly this one item, then create its base form, bound only if it was.
    return unless quest::handin({ $item_id => 1 });

    $npc->Emote("drains the ascendant power away, leaving only the item's original form.");
    # SummonFixedItem is the no-upgrade summon. SummonItem would route through
    # SummonApocItem and immediately add a tier back to the base item.
    $client->SummonFixedItem($base_id, -1, $inst->IsAttuned() ? 1 : 0);
    plugin::Whisper("Done. Your item has been restored.");
}

1;
