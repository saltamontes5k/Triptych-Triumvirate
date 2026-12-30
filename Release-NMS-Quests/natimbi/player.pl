# Shadowed by natimbi/player.lua (Lua is registered before Perl); kept in sync
# so the Perl copy is still correct if the Lua script is ever removed.
sub EVENT_CLICKDOOR {
  if($doorid == 1) {
    # Ascendant (TLP-style access): completing either Vxed or Tipt opens Kod'Taz; sewers not required.
    my $cid = $client->CharacterID();
    my $kt = $client->GetAccountBucket("god.flags.kt");
    my $has_access = (defined($kt) && $kt eq "1")
      || $client->IsTaskCompleted(31) || $client->IsTaskCompleted(32) || $client->IsTaskCompleted(33)
      || defined($qglobals{god_kodtaz_access}) || defined($qglobals{god_tipt_access})
      || quest::get_data("$cid-god_vxed") ne "" || quest::get_data("$cid-god_tipt") ne "";
    if(!$has_access && quest::has_zone_flag(293) != 1) {
      $client->Message(15, "The monolith is dormant. Hail the stonespiritists of Vxed or Tipt to attune yourself before touching it.");
      return 1;
    }
    if(!defined($kt) || $kt ne "1") {
      $client->SetAccountBucket("god.flags.kt", "1");
    }
    if(quest::has_zone_flag(293) != 1) {
      quest::set_zone_flag(293);
      $client->Message(15, "The monolith hums with ancient power and recognizes your attunement. Kod'Taz, Broken Trial Grounds is now open to you.");
    }
  }
}

sub EVENT_ENTERZONE {
  # Ascendant: in a Planeshifter Tyrael instance, make the Cragbeast Queen available
  # (public natimbi keeps her 1am-3am game-time spawn condition "CBQ" / 5-day respawn).
  if ($instanceid > 0) {
    quest::spawn_condition("natimbi", $instanceid, 1, 1);
  }
  # Druid 1.5 Ritual Conduit: started at the Kod'Taz stone by natimbi/#druid_epic_trap.lua (EG fix 2026-11-16)
}

sub EVENT_LOOT {
  if ($looted_id == 62889) {  #Energized Noc Blood
	if (defined($qglobals{druid_epic}) && ($qglobals{druid_epic} > 5)) {
	  if (!defined($qglobals{druid_chest_natimbi})) {
			quest::setglobal("druid_chest_natimbi", "1", 5, "F"); 
			$x = $client->GetX();
			$y = $client->GetY();
			$z = $client->GetZ();
			quest::spawn2(283157,0,0,$x,$y,$z,0); # NPC: a_chest
		}
    }
  }
  return 0;
}
