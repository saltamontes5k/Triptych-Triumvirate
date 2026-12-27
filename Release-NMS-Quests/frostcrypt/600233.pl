# an_angry_shade - Frostcrypt raid 1 (NPC 600233) - single rampage.

sub EVENT_AGGRO {
  quest::shout("We were told to meditate... we were not told to forgive!");
  $npc->NPCSpecialAttacks("R", 0, 0); # rampage; reset=0 keeps DB abilities
}
