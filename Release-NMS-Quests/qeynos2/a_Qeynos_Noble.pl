# a Qeynos Noble -- the North Qeynos target of the Cazic-Thule favor
# (task 700118, activity 5).
#
# Deliberately NOT Lord Antonius Bayle: the real Antonius rules Qeynos a
# thousand years before this timeline and stands in Oceangreen Hills, so his
# name on a court noble here only confused players. This is one of the court's
# own -- someone with an ear the Cazic-Thule favor can poison.

sub EVENT_SAY {
    return unless $text =~ /hail/i;
    if ($client->IsTaskActive(700118)) {
        plugin::Whisper("The court is uneasy tonight, $name. There are whispers behind every pillar, and I confess I do not care for them.");
    } else {
        plugin::Whisper("You are not of the court, $name. Mind your betters.");
    }
}
