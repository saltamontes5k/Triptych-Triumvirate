# 12000210 - Orcish Adventurer (Seeds of Destruction tracker) - Bazaar.
# Reports the two Kerafyrm kills that open SoD, then the era capstone:
# Lord Brekt, Rider of Discord, in Korafax (stage UF), which opens Underfoot.
# Rasper-era scaffold: Age 13 SoF ends with both Kerafyrms; Age 14 SoD ends
# with Brekt; Age 15 UF ends with the First Creation.

my $stage_desc  = "Seeds of Destruction";
my $hero_desc   = "Kerafyrm must be destroyed within the Sleeper's Tomb, and again within Crystallos, Lair of the Awakened. The age itself is completed only when Lord Brekt, Rider of Discord, falls in Korafax.";
my $stage_key   = "SoD";

sub EVENT_SAY {
    if ($text=~/hail/i) {
        plugin::ConvertFlags($client);
        if (plugin::is_stage_complete($client, $stage_key)) {
            plugin::YellowText("You have access to the $stage_desc.");
        } else {
            if (plugin::is_stage_complete_2($client, $stage_key)) {
                plugin::YellowText("You will have access to the $stage_desc when the time-lock is expired.");
            } else {
                plugin::NPCTell("To gain access to the $stage_desc, the path of the [hero] lies before you.");
            }
        }

        if (plugin::GetSubflag($client, 'UF', 'lord brekt')) {
            plugin::YellowText("The age is complete: Lord Brekt has fallen, and the Underfoot opens.");
        } else {
            plugin::NPCTell("The age is not complete until Lord Brekt, Rider of Discord, falls in Korafax. Hail the memory he leaves to claim the Underfoot.");
        }
    }
    elsif (!plugin::is_stage_complete($client, $stage_key)) {
        if ($text =~/hero/i) {
            plugin::NPCTell($hero_desc);
            plugin::list_stage_prereq($client, $stage_key);
        }
    }
}
