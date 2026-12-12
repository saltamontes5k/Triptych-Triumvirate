# 12000209 - Rebel Clockwork (Secrets of Faydwer tracker) - Bazaar.
# Reports Solteris access (stage SoF), then the age capstone: Kerafyrm in
# Crystallos and again in the Sleeper's Tomb, which completes the SoF age
# and opens Seeds of Destruction (stage SoD).

my $stage_desc  = "Secrets of Faydwer";
my $hero_desc   = "Solusek Ro and Mayong Mistmoore must both be slain upon Solteris, the Throne of Ro. The age is completed only when Kerafyrm falls in Crystallos and again in the Sleeper's Tomb.";
my $stage_key   = "SoF";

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

        if (plugin::GetSubflag($client, 'SoD', 'kerafyrm')
            && plugin::GetSubflag($client, 'SoD', 'kerafyrm-crystallos')) {
            plugin::YellowText("The age is complete: both Kerafyrms have fallen, and Seeds of Destruction opens.");
        } else {
            plugin::NPCTell("The age is not complete until Kerafyrm falls in Crystallos and again in the Sleeper's Tomb.");
        }
    }
    elsif (!plugin::is_stage_complete($client, $stage_key)) {
        if ($text =~/hero/i) {
            plugin::NPCTell($hero_desc);
            plugin::list_stage_prereq($client, $stage_key);
        }
    }
}
