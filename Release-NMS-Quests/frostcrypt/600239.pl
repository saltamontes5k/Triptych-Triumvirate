# Frostslash - Frostcrypt raid 1 (NPC 600239) - flurries.

sub EVENT_AGGRO {
  quest::shout("Frost to slash, slash to frost!");
  $npc->NPCSpecialAttacks("F", 0, 0); # flurry; reset=0 keeps DB abilities
}
