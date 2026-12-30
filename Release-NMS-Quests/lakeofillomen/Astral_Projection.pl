# items: 1687
sub EVENT_SAY {
 if($text=~/hail/i){
  quest::emote("ignores you.");
 }
}

sub EVENT_ITEM {
 # Level checked before the hand-in so an under-level character keeps the Eye (FORK_FIXES.md F66/F118).
 # Class is deliberately not gated here: this tree unlocks epics for every class.
 if(($ulevel>=46) && plugin::check_handin(\%itemcount, 1687 => 1)){
   my $x = $npc->GetX();
   my $y = $npc->GetY();
   my $z = $npc->GetZ();
   my $h = $npc->GetHeading();
  # Monk Epic 1.0
  quest::depop();
  # Spawn: Vorash
  quest::spawn2(85211,0,0,$x,$y,$z,$h); # NPC: Vorash
  # Spawn: Deep
  quest::spawn2(85223,0,0,$x,$y,$z,$h); # NPC: Deep
 }
  else {
    quest::say("I have no use for this, $name.");
  }
  plugin::return_items(\%itemcount);
}
# End of File