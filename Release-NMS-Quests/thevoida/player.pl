# SoD progression: The Void version gate (miscProgression rules).
# Version 24 is Xebuxoruk's Void raid arena, not SoD content: entry is
# gated on the Quarm kill by global/global_player.pl, so the SoD void gate
# must not eject those players.
sub EVENT_ENTERZONE {
    return if $client->GetZoneInstanceVersion() == 24;
    plugin::SodGateVoid($client, 'thevoida');
}
