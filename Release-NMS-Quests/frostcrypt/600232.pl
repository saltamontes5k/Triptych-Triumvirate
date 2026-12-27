# a_fuming_shade - Frostcrypt raid 1 (NPC 600232) - AE rampage, cures itself.

sub EVENT_AGGRO {
  quest::shout("The fury of the dead fumes within us!");
  $npc->NPCSpecialAttacks("R", 0, 0); # rampage; reset=0 keeps DB abilities
}
