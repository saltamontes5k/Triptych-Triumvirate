#Kromrif Soldier for ring 8

sub EVENT_SPAWN {
  quest::settimer(91,1000);
}

sub EVENT_TIMER {
  if ($timer == 91) {
    quest::depopall(116548);
  }
}

sub EVENT_SIGNAL {
  # Ring 7: Corbin Blackwell's escort (Corbin_Blackwell.lua) sends 1 to the
  # soldiers it spawns: attack him (116009, spawned by #Corbin_Blackwell), as
  # Kromrif_Soldier.lua intends; this ID script shadows that file for 116548.
  # The distance check keeps the Ring 8 soldiers (same NPC type) out of it.
  if ($signal == 1) {
    my $corbin = $entity_list->GetMobByNpcTypeID(116009); # NPC: Corbin_Blackwell (escort)
    if ($corbin && $npc->CalculateDistance($corbin) < 500) {
      quest::attacknpctype(116009);
    }
  }
}