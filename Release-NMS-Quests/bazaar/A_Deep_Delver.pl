# 1120001424 - A Deep Delver (Underfoot tracker) - Bazaar.
# Underfoot opens on Lord Brekt (stage UF); the First Creation (stage PostUF)
# completes the era and opens the post-Underfoot custom gate. Hails the memory
# (A Little Bird, NPC 26000) that each boss leaves behind to write the flag.

my $stage_key = 'UF';
my $post_key  = 'PostUF';

sub EVENT_SAY {
    if ($text =~ /hail/i) {
        plugin::ConvertFlags($client);
        plugin::NPCTell("The Underfoot answers to those who ended the Discord's last rider. Show me what the stone remembers.");

        if (plugin::is_stage_complete($client, $stage_key)) {
            plugin::YellowText("You have access to the Underfoot.");
        } else {
            if (plugin::is_stage_complete_2($client, $stage_key)) {
                plugin::YellowText("You will have access to the Underfoot when the time-lock is expired.");
            } else {
                plugin::NPCTell("The Underfoot opens only when Lord Brekt, Rider of Discord, falls in Korafax. The [hero] path is yours to walk.");
            }
        }
        plugin::list_stage_prereq($client, $stage_key);

        if (plugin::is_stage_complete($client, $post_key)) {
            plugin::YellowText("The Underfoot is complete: the First Creation has fallen, and the post-Underfoot path opens.");
        } else {
            plugin::YellowText("The Underfoot is not complete until the First Creation falls in the Convorteum.");
            plugin::list_stage_prereq($client, $post_key);
        }
        return;
    }

    if ($text =~ /hero/i) {
        plugin::NPCTell("Lord Brekt, Rider of Discord, must fall in Korafax. Then walk the seven wards of the Convorteum and end the First Creation.");
        plugin::list_stage_prereq($client, $stage_key);
        plugin::list_stage_prereq($client, $post_key);
    }
}
