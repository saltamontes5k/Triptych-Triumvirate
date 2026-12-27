# Icegrind - Frostcrypt raid 1 (NPC 600238) - single target rampage.

sub EVENT_AGGRO {
  quest::shout("The grind of ice upon bone!");
  $npc->NPCSpecialAttacks("R", 0, 0); # rampage; reset=0 keeps DB abilities
}
