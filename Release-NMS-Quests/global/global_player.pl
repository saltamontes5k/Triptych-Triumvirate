sub EVENT_SIGNAL {
    if ($signal == 666) {
        plugin::UpdateTriuneOfFateAward($client);
        return;
    }

    if ($signal == 100) {
        # This needs to be refactored into a source method
        my $semaphore_title = $client->GetBucket('flag-semaphore');
        if ($semaphore_title) {
            plugin::AddTitleFlag($semaphore_title, $client);
            $client->DeleteBucket('flag-semaphore');
        }
        plugin::EnableTitles($client);
    } 
}

sub EVENT_ENTERZONE {
    # NMS: Fabled Season Synchronization. Automatically turns on/off 100% Fabled spawns based on rule.
    my $fabled_active = quest::get_rule("Custom:EnableFabledMobs") eq "true" ? 2 : 1;
    quest::spawn_condition($zonesn, $instanceid, 99, $fabled_active);

    my $default_size = $client->GetDefaultRaceSize();
    $client->ChangeSize($default_size);

	plugin::CommonCharacterUpdate($client);

    # Deity blessing passive (e.g. Tunare's damage shield).
    plugin::BlessingOnEnterZone($client);

    # Delayed philanthropist platinum grants (Ben Affactor / ascendant_philanthropist.pl).
    eval { plugin::Philanthropist_PickupGrants($client); };

    # April Fools size prank (ascendant_april_fools.pl).
    eval { plugin::AprilFools_OnZoneIn($client); };

    # Catch-up grant for existing Drakkin characters (and re-verifies on every zone).
    plugin::GrantDrakkinBreathWeapon($client);

    # SoD mercenary tier cap backfill (Custom:SoDMercTiers bucket refresh).
    eval { plugin::SodMercTierBackfill($client); };

	# Xebuxoruk's Void arena: thevoida v24 is post-Quarm content, not SoD.
	# Gate it on the Quarm stage instead of the atlas' SoD gate so a
	# Quarm-killed raider is not bounced to the Bazaar on zone-in.
	if ($zonesn eq 'thevoida' && $client->GetZoneInstanceVersion() == 24) {
		if (!$client->GetGM() && !plugin::is_stage_complete($client, 'FNagafen')) {
			$client->Message(4, "Your vision blurs. You lose conciousness and wake up in a familiar place.");
			$client->MovePC(219, 298, 919, 8, 0); # Potimea sundial: hourglass entry.
		}
	}
	elsif (!plugin::is_eligible_for_zone($client, $zonesn)) {
		$client->Message(4, "Your vision blurs. You lose conciousness and wake up in a familiar place.");
		$client->MovePC(151, 185, -835, 4, 390); # Bazaar Safe Location.
    }

    if (!$client->IsTaskCompleted(3) && !$client->IsTaskActive(3)) {
        $client->AssignTask(3);
    } elsif ($client->IsTaskCompleted(3) && (!$client->IsTaskCompleted(4) && !$client->IsTaskActive(4))) {
        $client->AssignTask(4);
    }

    # A ring left worn from an earlier session finishes the first tutorial step
    # on zone-in. There used to be a 2-second TutorialRingCheck poll here; every
    # IsTaskActivityActive() call writes two [Tasks] log lines and GM clients
    # receive those as chat, so the poll flooded GM consoles. The check now runs
    # only on the events that can change the answer: zone-in, equip, exp gain.
    tutorial_ring_check($client);

    my $entity_list = plugin::val('$entity_list');
    my @npcs = $entity_list->GetNPCList();
    if (plugin::IsNMS() && $instanceid) {
        foreach my $npc (@npcs) {
            my $expedition = quest::get_expedition();
            if ($expedition) {
                plugin::ScaleInstanceNPC($npc, $expedition->GetMemberCount());
            }
        }
    }

    if (IsDayNightZone($zonesn)) {
        UpdateDayNightCycle($zonesn, $instanceid, $zonetime);
        quest::settimer("DayNightTimer", 30);
    }

    # NMS: Cake Defense cleanup. Shroud forms persist across zones by design,
    # so a cake shroud (race 629) that leaves rivervale v202 -- zone-out,
    # bind release after a failed defense, instance expiry -- is restored
    # here. The silent variant writes no packets: the fresh zone-in spawn
    # data already carries the real form. The sticky icing goes with it.
    # GMs keep the form anywhere (the keeper hands mission forms out to them);
    # the mission-zone-only rule is for players.
    if (!$client->GetGM()
        && $client->GetShroudID() == 110125
        && !($zonesn eq 'rivervale' && $client->GetZoneInstanceVersion() == 202)) {
        $client->BuffFadeBySpellID(13836); # Parsing Root: the actual cake root (kept in sync with #Cake_Defense_Baker.lua)
        $client->BuffFadeBySpellID(44025);
        $client->RemoveShroudSilent();
    }

    # NMS: Dwarven Keg Wedding cleanup. A keg shroud (race 377) that leaves
    # kaladima v25 -- zone-out, bind release after a failed wedding, instance
    # expiry -- is restored here. Race 377 is the stock barrel/keg model; the
    # shroud is only ever applied inside the version 25 expedition.
    if (!$client->GetGM()
        && $client->GetShroudID() == 100125
        && !($zonesn eq 'kaladima' && $client->GetZoneInstanceVersion() == 25)) {
        $client->RemoveShroudSilent();
    }

    # NMS: Boat Lesson cleanup. A boat shroud (race 141, spirit template
    # 140140) that leaves oot v29 -- zone-out, bind release after a failed
    # lesson, instance expiry -- is restored here. Race 141 is the stock
    # rowboat model (a_boat) and is only ever worn inside the version 29
    # expedition; the levitation goes with it.
    if (!$client->GetGM()
        && $client->GetShroudID() == 140140
        && !($zonesn eq 'oot' && $client->GetZoneInstanceVersion() == 29)) {
        $client->BuffFadeBySpellID(2894); # stock Levitation (kept in sync with #Boat_Lesson_Controller.lua)
        $client->RemoveShroudSilent();
    }

    # NMS: King of the Monsters cleanup. A Moorwalker kaiju shroud (race 436,
    # the basilisk, spirit template 140240) that leaves moors v40 -- zone-out,
    # bind release after a failed hunt, instance expiry -- is restored here.
    # Race 436 is the stock basilisk model; the shroud is only ever worn
    # inside the version 40 expedition.
    if (!$client->GetGM()
        && $client->GetShroudID() == 140240
        && !($zonesn eq 'moors' && $client->GetZoneInstanceVersion() == 40)) {
        $client->RemoveShroudSilent();
    }

    # NMS: Midnight Snack cleanup. A dwarven ghost shroud (race 117 texture
    # 3, the Garanel Rucksif hull, spirit template 140340) that leaves
    # skyshrine v41 -- zone-out, bind release after a failed binge, instance
    # expiry -- is restored here. Race 117 is the stock dwarf ghost model;
    # the shroud is only ever worn inside the version 41 expedition.
    if (!$client->GetGM()
        && $client->GetShroudID() == 140340
        && !($zonesn eq 'skyshrine' && $client->GetZoneInstanceVersion() == 41)) {
        $client->RemoveShroudSilent();
    }

    # NMS: Derelict Space Station cleanup. A Master Officer armor shroud
    # (race 323, the animated armor hull, spirit template 140440) that
    # leaves netherbian v66 -- zone-out, bind release after a failed purge,
    # instance expiry -- is restored here. Race 323 is the stock animated
    # armor model; the shroud is only ever worn inside the version 66
    # expedition.
    if (!$client->GetGM()
        && $client->GetShroudID() == 140440
        && !($zonesn eq 'netherbian' && $client->GetZoneInstanceVersion() == 66)) {
        $client->RemoveShroudSilent();
    }

    # NMS: Pottery Trial cleanup. A clay golem shroud (race 17, the muddite
    # hull -- or race 379, the a_clay_vase pot illusion the controller lays
    # over it from the baking stage on) that leaves beholder v80 -- zone-out,
    # bind release after a failed trial, instance expiry -- is restored here.
    # Race 17 is only ever worn inside the version 80 expedition; the clay
    # toughenings go with it.
    if (!$client->GetGM()
        && $client->GetShroudID() == 120125
        && !($zonesn eq 'beholder' && $client->GetZoneInstanceVersion() == 80)) {
        $client->BuffFadeBySpellID(44033); # Clay Toughening I (kept in sync with #Pottery_Trial_Controller.lua)
        $client->BuffFadeBySpellID(44034); # Clay Toughening II
        $client->RemoveShroudSilent();
    }

    # NMS: Defending the Lair cleanup. The dragon shroud (spirit template
    # 140555, race 49) that leaves soldungb v44 -- zone-out, bind release,
    # instance expiry -- is restored here. The dragon hull is only ever worn
    # inside the version 44 expedition (kept in sync with
    # #Defending_the_Lair_Controller.lua).
    if (!$client->GetGM()
        && $client->GetShroudID() == 140555
        && !($zonesn eq 'soldungb' && $client->GetZoneInstanceVersion() == 44)) {
        $client->RemoveShroudSilent();
    }

    # NMS: Brains! cleanup. The zombie shroud (race 70, spirit template 140640)
    # that leaves rivervale v60 -- zone-out, release after a wipe, instance
    # expiry -- is restored here. The shroud is only ever worn inside the
    # version 60 expedition (kept in sync with rivervale/#Brains_Controller.lua).
    if (!$client->GetGM()
        && $client->GetShroudID() == 140640
        && !($zonesn eq 'rivervale' && $client->GetZoneInstanceVersion() == 60)) {
        $client->RemoveShroudSilent();
    }
}

sub EVENT_RESPAWN {
    # Re-apply deity blessing passives (e.g. Tunare's damage shield) after death,
    # which strips buffs but does not fire EVENT_ENTERZONE.
    plugin::BlessingOnEnterZone($client);
}

sub EVENT_EXP_GAIN {
    plugin::CustomEventExpGainEntry();

    # Tutorial quest 2: the upgraded ring tiers only appear through experience,
    # so this is where a finished evolution is noticed (see tutorial_ring_check).
    tutorial_ring_check($client);
}

sub EVENT_AA_EXP_GAIN {
    plugin::CustomEventAAExpGainEntry();
}

sub EVENT_EQUIP_ITEM_CLIENT {
    plugin::CustomEventItemEquipEntry();

    # Tutorial quest 2 ("... begins with the first steps.", task 4). The ring is
    # upgraded through the Inventory window's Evolution tab now, but wearing it
    # is what credits the first step - activation only gates evolution progress.
    tutorial_ring_check($client);

    # The Legendary ring is the tutorial's sympathetic-proc example.
    if ($item_id == 2150000) {
        plugin::dispatch_popup("symp_tutorial");
    }

    symp_proc_tutorial_helper($item_id, $client);
}

sub EVENT_UNEQUIP_ITEM_CLIENT {
    plugin::CustomEventItemUnequipEntry();
}

sub EVENT_DESTROY_ITEM_CLIENT {
    if ($item_id == 2827) {
        my $account_key 	= $client->AccountID() . "-ess-items-destroyed";
        quest::set_data($account_key, (quest::get_data($account_key) || 0) + 1);
    }

    plugin::CustomEventDestroyEntry($item, $quantity);
}

sub EVENT_CONNECT {
    if (plugin::GetSoulmark($client)) {
        plugin::DisplayWarning($client);
    }
   
    plugin::CommonCharacterUpdate($client);
    plugin::OnLoginUpdate($client);

    # Deity blessing cache (zone memory; load-time sync only, no per-hit bucket reads).
    plugin::BlessingSyncState($client);

    # Delayed philanthropist platinum grants (Ben Affactor / ascendant_philanthropist.pl).
    eval { plugin::Philanthropist_PickupGrants($client); };

    if (!$client->GetBucket("First-Login")) {
        $client->SetBucket("First-Login", 1);
		$client->SummonItemIntoInventory({ item_id => 18471, charges => -1 }); #A Shimmering Writ
        $client->Message(263, "You find a water-stained note in your pocket.");
		$client->SetBucket('FirstLogin', 1);

        my $name = $client->GetCleanName();
        my $full_class_name = plugin::GetPrettyClassString($client);

        plugin::WorldAnnounce("$name ($full_class_name) has logged in for the first time.");        
        plugin::AwardSeasonalItems($client);
    }

    if (plugin::MultiClassingEnabled()) {
        if (!$client->IsTaskCompleted(3) && !$client->IsTaskActive(3)) {
            $client->AssignTask(3);
        } elsif ($client->IsTaskCompleted(3) && (!$client->IsTaskCompleted(4) && !$client->IsTaskActive(4))) {
            $client->AssignTask(4);
        }

        plugin::dispatch_popup("welcome");
    }

    # Same v24 carve-out as EVENT_ENTERZONE for characters connecting while
    # already inside Xebuxoruk's Void arena.
    if ($zonesn eq 'thevoida' && $client->GetZoneInstanceVersion() == 24) {
        if (!$client->GetGM() && !plugin::is_stage_complete($client, 'FNagafen')) {
            $client->Message(4, "Your vision blurs. You lose conciousness and wake up in a familiar place.");
            $client->MovePC(219, 298, 919, 8, 0);
        }
    }
    elsif (!plugin::is_eligible_for_zone($client, $zonesn)) {
		$client->Message(4, "Your vision blurs. You lose conciousness and wake up in a familiar place.");
		$client->MovePC(151, 185, -835, 4, 390); # Bazaar Safe Location.
	}

}

sub EVENT_DISCONNECT {
    # Removes invulnerability effects when disconnecting from the server.
    $client->BuffFadeByEffect(40);
}

sub EVENT_POPUPRESPONSE {
    plugin::check_tutorial_popup_response($popupid, $client);  
       
    if ($popupid == 58240) {        
        my $x = $client->GetEntityVariable("bazaar_x") + int(rand(11)) - 5;
        my $y = $client->GetEntityVariable("bazaar_y") + int(rand(11)) - 5;
        my $z = $client->GetEntityVariable("bazaar_z");
        my $h = $client->GetEntityVariable("bazaar_h");
        my $bind_loc = $client->GetEntityVariable("bazaar_zone");

        $client->SetBucket("Return-X", $client->GetX());
        $client->SetBucket("Return-Y", $client->GetY());
        $client->SetBucket("Return-Z", $client->GetZ());
        $client->SetBucket("Return-H", $client->GetHeading());
        $client->SetBucket("Return-Zone", $zoneid);
        $client->SetBucket("Return-Instance", $instanceid);

        $client->SpellEffect(218,1);
        $client->MovePC($bind_loc, $x, $y, $z, rand(512));
    }
}

sub EVENT_TASK_COMPLETE {
    if ($task_id == 3 && !$client->IsTaskCompleted(4)) {
        $client->AssignTask(4);

        # The ring may already be worn when the task arrives.
        tutorial_ring_check($client);
    }

    # Deity blessing system: rank advancement quest completion (ranks 1-10).
    plugin::BlessingGrantRank($client, $task_id);

    # SoD progression (miscProgression): theme/raid chain flags.
    plugin::SodOnTaskComplete($client, $task_id);
}

sub EVENT_DAMAGE_GIVEN {
    plugin::BlessingOnDamageGiven($client, $entity_id, $damage, $spell_id, $is_damage_shield, $is_buff_tic, $special_attack);
}

sub EVENT_DAMAGE_TAKEN {
    plugin::BlessingOnDamageTaken($client, $entity_id, $damage, $spell_id, $is_damage_shield, $is_buff_tic);
    return 0;   # never override incoming damage
}

sub EVENT_CAST {
    plugin::BlessingOnCast($client, $spell_id, $target_id, $target, $spell);
}

sub EVENT_LEVEL_UP {
    plugin::CommonCharacterUpdate($client);

    if ($client->GetGM()) {
        return;
    }

    plugin::GrantDrakkinBreathWeapon($client);

    my $new_level = $client->GetLevel();
    my $char_max_level = $client->GetBucket("CharMaxLevel");
    
    if ($new_level == $char_max_level) {
        my $name = $client->GetCleanName();
        my $full_class_name = plugin::GetPrettyClassString($client);

        plugin::WorldAnnounce("$name ($full_class_name) has reached Level $new_level.");
    }
}

sub EVENT_CLICKDOOR {
	my $target_zone = plugin::get_target_door_zone($zonesn, $doorid, $version);

    if (!plugin::is_eligible_for_zone($client, $target_zone, 1)) {		
		return 1;
    }
}

sub EVENT_WARP {
    my $name = $client->GetCleanName();
    my $current_x = $client->GetX();
    my $current_y = $client->GetY();
    my $current_z = $client->GetZ();
    my $distance = sqrt(($current_x - $from_x) ** 2 + ($current_y - $from_y) ** 2 + ($current_z - $from_z) ** 2);
    my $account_key = $client->AccountID() . "-WarpCount";
    my $soulmark = quest::get_data($client->AccountID() . "-CheaterFlag");

    my @warp_events = plugin::DeserializeList(quest::get_data($account_key));

    # Enqueue the current warp event with timestamp
    push @warp_events, time();

    # Clean up array elements older than 30 days
    my $thirty_days_in_seconds = 30 * 24 * 60 * 60;
    @warp_events = grep { time() - $_ <= $thirty_days_in_seconds } @warp_events;

    # Count recent warp events
    my $recent_warp_count = scalar(@warp_events);

    my $enforcement = 0;

    quest::set_data($account_key, plugin::SerializeList(@warp_events));

    if ($distance > 100 || $soulmark) {
        my $admin_message = "Large Warp Detected. Character: $name Zone: $zonesn From: $from_x, $from_y, $from_z To: $current_x, $current_y, $current_z Distance: $distance";

        if ($soulmark) {
            $admin_message .= "\nAccount has Soulmark. Reason: $soulmark";            
        }

        if ($recent_warp_count) {
            $admin_message .= "\nPrevious 30-day Warp Count: $recent_warp_count";
        }

        if ($soulmark && $recent_warp_count > 10) {
            $admin_message .= "\nHigh 30-day Warp Count. Enforcement Engaged.";
            $enforcement = 1;
        }

        # Send the admin message
        quest::discordsend("monitor", $admin_message);
        quest::debug($admin_message);

        if ($enforcement) {
            $client->WorldKick();
        }
    }
}

sub EVENT_ALT_CURRENCY_MERCHANT_BUY {

    if ($item_id == 24151) {
        $client->AddAlternateCurrencyValue(1, 10);
        $client->RemoveAlternateCurrencyValue($currency_id, $item_cost);
        $client->RemoveItem(24151);
        plugin::YellowText("You unpack the bundle of Delivery Vouchers");
        return 1;
    }

    # The temporary reprieve (Bazaar, npc 344045) sells the Ascendant-tier
    # "Tome of Advancement - <AA>" items for Triune of Fate. The alt-currency
    # merchant window cannot filter by class, so cancel purchases of a tome
    # whose class line the buyer does not have before currency is spent.
    if ($npc_id == 344045) {
        my $tome_classes = int(quest::getitemstat($item_id, "classes") || 0);
        if ($tome_classes > 0 && ($client->GetClassesBitmask() & $tome_classes) == 0) {
            $client->Message(13, "That tome belongs to another class's advancement line. You cannot master it.");
            return 1;
        }
    }
}

sub EVENT_DISCOVER_ITEM {
    my $name = $client->GetCleanName();
    
    # Only announce upgraded items
    if ($itemid >= 700000) {        
        plugin::WorldAnnounceItem("$name has discovered: {item}.",$itemid);  
    }  
}

sub symp_proc_tutorial_helper {
    my $item_id = shift;
    my $client = shift;

    if ($item_id) {
        #pre-computed list of symp proc item ID bases
        my @sym_clicks = (
            6307, 6309, 6313, 7305, 900012, 900014, 1113, 1117, 1156, 1173, 
            1904, 2404, 5203, 5214, 5730, 5764, 6017, 6020, 6024, 6036, 
            6310, 6315, 6323, 6324, 6332, 6335, 6343, 6350, 6359, 6382, 
            6383, 6402, 6404, 6408, 6616, 6626, 7036, 7318, 7372, 7405, 
            10333, 10383, 10404, 10994, 11028, 11906, 11973, 12375, 13168, 
            13380, 13400, 13500, 13743, 13744, 13815, 13987, 13988, 13991, 
            14338, 14746, 14762, 20627, 21798, 21863, 21885, 21886, 21892, 
            22819, 22890, 23498, 24745, 24779, 24789, 24793, 25566, 25577, 
            25980, 25998, 26000, 26001, 26009, 26553, 27280, 27717, 28812, 
            28813, 28814, 28815, 28817, 28908, 29248, 29430, 29442, 30511, 
            31210, 31212, 31373, 62269, 68444, 68744, 68775, 68837, 69044, 
            69047, 69049, 69051, 69054, 69055, 69095, 69112, 69113, 69116, 
            69155
        );

        my $item_root = ($item_id % 1000000);

        if (grep { $_ == $item_root } @sym_clicks) {
            plugin::dispatch_popup("symp_tutorial", $client);
        }
    }
}

# Tutorial quest 2 ("... begins with the first steps.", task 4). The Simple
# Ring of the Hero (150000) is upgraded through the Inventory window's
# Evolution tab now, not the Power Source slot:
#   activity 0 -- the ring is worn in an equipment slot (activation not required)
#   activity 1 -- the Enchanted tier (1150000) is on the character
#   activity 2 -- the Legendary tier (2150000) is on the character
# Activation still decides whether the ring earns evolution progress, but the
# first step completes on wearing it. The Evolution tab toggle sends no quest
# event, so gating the step on it left the task stuck - and the 2-second poll
# that watched for the toggle made IsTaskActivityActive() log four [Tasks]
# lines per tick, which GM clients receive as chat.
# A finished evolution drops the new tier on the cursor, so the upgraded tiers
# are matched wherever the character carries them: equipment slots 0-22, general
# inventory 23-30 and the cursor slot 31 (RoF2 possessions layout).
# Called from zone-in, equip, exp gain and task assignment.
sub tutorial_ring_check {
    my $client = shift;

    return unless $client && $client->IsTaskActive(4);

    my %ring_tier = (150000 => 1, 1150000 => 2, 2150000 => 3);
    my $worn_tier = 0;
    my $best_tier = 0;

    for my $slot (0 .. 31) {
        my $inst = $client->GetItemAt($slot);
        next unless $inst;

        my $tier = $ring_tier{$inst->GetID()};
        next unless $tier;

        $best_tier = $tier if $tier > $best_tier;
        $worn_tier = $tier if ($slot <= 22 && $tier > $worn_tier);
    }

    # Query an activity only when there is something to credit, so a check that
    # changes nothing writes no [Tasks] log lines.
    $client->UpdateTaskActivity(4, 0, 1) if ($worn_tier > 0 && $client->IsTaskActivityActive(4, 0));
    $client->UpdateTaskActivity(4, 1, 1) if ($best_tier >= 2 && $client->IsTaskActivityActive(4, 1));
    $client->UpdateTaskActivity(4, 2, 1) if ($best_tier >= 3 && $client->IsTaskActivityActive(4, 2));
}

sub EVENT_COMBINE_VALIDATE {
	if ($recipe_id == 10344) {
		if ($validate_type =~/check_zone/i) {
			if ($zone_id != 289 && $zone_id != 290) {
				return 1;
			}
		}
	}

	if ($recipe_id == 19908 || $recipe_id == 19917) {
		if ($validate_type =~/check_zone/i) {
			if ($zone_id != 317) {
				return 1;
			}
		}
	}

    if ($recipe_id == 927863) {
        my $name = $client->GetCleanName();
        plugin::WorldAnnounceItem("$name has forged the {item} within the Crucible of the Elements! Hail the Prismatic Conquerer!", 2017730);
        plugin::AddTitleFlag(678, $client);
    }

    if ($recipe_id == 927864) {
        my $name = $client->GetCleanName();
        plugin::WorldAnnounceItem("$name has claimed the {item} from the grasp of history! Hail the Truthbearer!", 2017731);
        plugin::AddTitleFlag(679, $client);
    }
	
	return 0;
}

# Aiden Silverwing - "Lost Heirlooms" / Silverwing Charm tier combines.
# Each of the nine quest recipes combines a family trinket with a shard in the
# Silverwing Lockbox (17335); the recipe grants nothing itself (quest=1).
our %SILVERWING_TIER = (
    993001 => { melee => 79624, caster => 79625 }, # Shiny / Glinting Loop
    993002 => { melee => 79628, caster => 79629 }, # Shimmering Circlet / Radiant Band
    993003 => { melee => 79632, caster => 79633 }, # Blazing Choker / Scintillating Lavaliere
    993004 => { melee => 79636, caster => 79637 }, # Gleaming Signet / Lustrous Insignia
    993005 => { melee => 79640, caster => 79641 }, # Shimmering Pauldrons / Radiant Shoulderpads
    993006 => { melee => 79644, caster => 79645 }, # Shimmerthread Cloak / Pearlthread Drape
    993007 => { melee => 79648, caster => 79649 }, # Polished Mask / Lustrous Visage
    993008 => { melee => 79652, caster => 79653 }, # Studded Girdle / Scintillating Sash
    993009 => { melee => 79655, caster => 79656 }, # Polished / Jeweled Band
);

sub EVENT_COMBINE_SUCCESS {
    if ($recipe_id =~ /^1090[4-7]$/) {
        $client->Message(1,
            "The gem resonates with power as the shards placed within glow unlocking some of the stone's power. ".
            "You were successful in assembling most of the stone but there are four slots left to fill, ".
            "where could those four pieces be?"
        );
    }
    elsif ($recipe_id =~ /^10(903|346|334)$/) {
        my %reward = (
            melee  => {
                10903 => 67665,
                10346 => 67660,
                10334 => 67653
            },
            hybrid => {
                10903 => 67666,
                10346 => 67661,
                10334 => 67654
            },
            priest => {
                10903 => 67667,
                10346 => 67662,
                10334 => 67655
            },
            caster => {
                10903 => 67668,
                10346 => 67663,
                10334 => 67656
            }
        );
        my $type = plugin::ClassType($class);
        quest::summonfixeditem($reward{$type}{$recipe_id});
        quest::summonfixeditem(67704); # Item: Vaifan's Clockwork Gemcutter Tools
        $client->Message(1,"Success");
    }
    elsif (exists $SILVERWING_TIER{$recipe_id}) {
        # The nine tier combines are quest recipes (quest=1), so the engine hands
        # out nothing; give the class-appropriate result of the Silverwing trinket.
        my $type = plugin::ClassType($class);
        my $result = ($type eq "melee" || $type eq "hybrid")
            ? $SILVERWING_TIER{$recipe_id}{melee}
            : $SILVERWING_TIER{$recipe_id}{caster};
        quest::summonfixeditem($result);
    }
    elsif ($recipe_id == 13412) {
        # Ranger 1.5: Seed and Blessings combined in Fertile Earth.
        my $cur = $client->GetGlobal("ranger_epic") || 0;
        if ($cur == 2) {
            quest::setglobal("ranger_epic", "3", 5, "F");
        }
    }
    elsif ($recipe_id == 13413) {
        # Ranger 1.5: Heartwood Blade (Wind-blessed Heartwood + Block of Purest Silver).
        my $cur = $client->GetGlobal("ranger_epic") || 0;
        if ($cur >= 3 && $cur < 5) {
            quest::setglobal("ranger_epic", "5", 5, "F");
        }
    }
    elsif ($recipe_id == 19914 || $recipe_id == 19915) {
        # Ranger 2.0: Spirit Cage (Crooked Cage + elemental parts).
        # Allow it to complete from state 6 too, in case the player assembles
        # the cage before turning in the Travelers Journal.
        my $cur = $client->GetGlobal("ranger_epic") || 0;
        if ($cur >= 6 && $cur < 8) {
            quest::setglobal("ranger_epic", "8", 5, "F");
        }
    }
    elsif ($recipe_id == 19908) {
        # Druid 2.0: free Yuisaha in Anguish; he grants Essence of Rainfall.
        quest::summonitem(62883);
        if ($client->GetZoneID() == 317) {
            quest::unique_spawn(317115, 0, 0, 358, 4436, 208, 504);
        }
    }
    elsif ($recipe_id == 19917) {
        # Ranger 2.0: combine the Globe in the Elemental Ice Spirit Cage to call Oshimai.
        if ($client->GetZoneID() == 317) {
            quest::unique_spawn(317113, 0, 0, 513, 4783, 278, 504);
        }
    }
    elsif ($recipe_id == 19919) {
        # Enchanter 2.0: Oculus of Persuasion + Purifying Crystal hidden-flag combine.
        my $cur = $client->GetGlobal("ench_epic") || 0;
        if ($cur == 8) {
            quest::setglobal("ench_epic", "9", 5, "F");
        }
    }
}

our %SWAP_ITEM_MAP = (
    # Gauntlet and Hammer swaps
    11668 => 11669,
    11669 => 11668,
    
    # Epic swaps
    14383 => 800000,
    10099 => 800001,
    800000 => 14383,
    800001 => 10099,
);

our %CYCLE_ITEM_MAP = (
    2017731 => 2017734,
    2017734 => 2017735,
    2017735 => 2017815,
    2017815 => 2017816,
    2017816 => 2017817,
    2017817 => 2017818,
    2017818 => 2017731,
);

sub check_map {
    my ($spell_map_ref, $ret_item) = @_;
    my $playerClassBitmask = $client->GetClassesBitmask();
    foreach my $array_ref (@$spell_map_ref) {
         if ($playerClassBitmask & $array_ref->[0]) {
	     if (!$client->HasSpellScribed($array_ref->[2]) && !$client->HasDisciplineLearned($array_ref->[2])) {
	         push(@task_ids, $array_ref->[1]);
	     }
         }
    }
    if (scalar @task_ids > 0) {
        $client->TaskSelectorNoCooldown(@task_ids);
    } else {
        $client->SummonItem($ret_item);
	$client->Message(15, "You have already learned everything you can from this rune.");
    }
}

sub EVENT_ITEM_CLICK_CAST_CLIENT {
    if (plugin::CustomEventItemClickCastEntry()) {
        return;
    }

    if ($spell_id == 36878) {
        if (plugin::HasTitle($item_id)) {
            $client->Message(289, "You already have that title, and cannot claim it again.");
        } else {
            plugin::AddTitleFlag($item_id, $client);
        }
	}

    if ($spell_id == 1823 || $spell_id == 1824 || $spell_id == 26508) {
        plugin::transform_item($client, $item_id, $slot_id, \%SWAP_ITEM_MAP, 0);
    }
    
    if ($spell_id == 36874) {
        plugin::transform_item($client, $item_id, $slot_id, \%CYCLE_ITEM_MAP, 1);    	
    }

    # =====================================================================
    #  THJ Easter Egg event:  Crack the Egg (spell 36882)
    #    - 24131 Easter Egg          -> hatch on click if mature, else crack
    #    - 24154 Fully Incubated Egg -> crack for the rare table
    #  Incubation % is stored on the item's "Exp" custom data (set by exp.cpp).
    #  Rewards summon via single-arg SummonFixedItem (no slot) to avoid
    #  SummonApocItem re-tiering under RuleB(Custom, DoItemUpgrades).
    # =====================================================================
    if ($spell_id == 36882) {
        my $HATCH_AT = 100;

        # plain egg -> common filler table (weighted: repeats = higher weight)
        my @plain_rewards = (
            24138, 24138, 24138,            # Assorted Jellybeans  (heavy filler)
            24132, 24132,                   # Easter Basket (100% WR bag)
            24139, 24140,                   # Bunnystaff / Bunnybow glamours
            24141, 24142, 24143, 24144,     # Eggstaff glamours
            24112, 24113, 24114, 24115,     # Eggbeater glamours
            24116, 24117,                   # Bunnyfist / Bunnyblade glamours
            24145, 24146, 24147, 24148, 24149, # Rabbit petamorph wands
            24156, 24157, 24158, 24159,     # Bunny statuettes (filler)
            24184, 25862                    # Chocolate / Festive bunny statuettes
        );
        # fully-incubated -> rare table (mount weighted low)
        my @full_rewards = (
            24138, 24138, 24138,            # filler (still some jellybeans)
            24132, 24132,                   # free basket still attainable
            24153,                          # War Bunny's Bridle (mount - RARE)
            24133,                          # Polished Egg of Rage       (aug)
            24134,                          # Egg of Armored Protection  (aug)
            24135,                          # Egg of Abominable Rituals  (aug)
            24136,                          # Frozen Egg of Stamina      (aug)
            24137,                          # Flawless Egg of Deftness   (aug)
            21824                           # Bunny Helm glamour (armour)
        );

        my $egg_base = $item_id % 1000000;
        my $is_mature = ($egg_base == 24154);

        my $name = $client->GetCleanName();

        # ---- egg is mature -> hatch it, then crack for a rare reward ----
        if ($egg_base == 24131) {
            my $exp = 0 + ($item ? $item->GetCustomData("Exp") : 0);
            if ($exp >= $HATCH_AT) {
                my %hatch_map = ( 24131 => 24154 );
                plugin::transform_item($client, $item_id, $slot_id, \%hatch_map, 0);
                $client->Message(15, "Your egg has fully incubated! Crack it for a rare reward.");
                my $hatch_name = quest::getitemname(24154);
                plugin::WorldAnnounce("$name has incubated a fully-grown $hatch_name!");
                return;
            }
        }

        # ---- otherwise crack the egg for a reward ----
        my @table = $is_mature ? @full_rewards : @plain_rewards;
        my $reward = $table[int(rand(scalar @table))];

        $client->SummonFixedItem($reward);

        # consume the clicked egg so it can't be re-cracked forever
        $client->DeleteItemInInventory($slot_id, 0, 1); # (slot, 0 = whole item, update client); Perl takes at most 3 args

        my $reward_name = quest::getitemname($reward);
        $client->Message(15, "You crack the egg and find: $reward_name.");
        return;
    }

    if ($spell_id == 36936) {
        @task_ids = ();
	my @spell_map = ([128, 78, 4872],
			 [16384, 79, 4875],
			 [32768, 80, 5031],
			 [2, 81, 4882],
			 [32, 82, 4884],
			 [8192, 83, 4878],
			 [4096, 84, 4886],
			 [64, 85, 5019],
			 [1024, 86, 4889],
			 [4, 87, 4893],
			 [8, 88, 4897],
			 [256, 89, 5017],
			 [16, 90, 4903],
			 [512, 91, 4899],
			 [1, 92, 5015],
			 [2048, 93, 4906]);
        $ret_id = 59906;
        check_map(\@spell_map, $ret_id); 
    }
    elsif ($spell_id == 36937) {
        @task_ids = ();
	my @spell_map = ([128, 94, 4873],
			 [16384, 95, 4876],
			 [2, 96, 4881],
			 [32, 97, 4885],
			 [8192, 110, 4879],
			 [4096, 111, 4888],
			 [1024, 112, 4891],
			 [4, 113, 4895],
			 [8, 114, 4898],
			 [16, 115, 4904],
			 [512, 116, 4901],
			 [2048, 117, 4907]);
	$ret_id = 59975;
        check_map(\@spell_map, $ret_id);
    }
    elsif ($spell_id == 36938) {
        @task_ids = ();
	my @spell_map = ([128, 118, 4871],
			 [16384, 119, 4874],
			 [2, 120, 4880],
			 [32, 121, 4883],
			 [8192, 122, 4877],
			 [4096, 123, 4887],
			 [1024, 124, 4890],
			 [4, 125, 4894],
			 [8, 126, 4896],
			 [16, 127, 4902],
			 [512, 128, 4900],
			 [2048, 129, 4905]);
	$ret_id = 59974;
        check_map(\@spell_map, $ret_id);
    }
    elsif ($spell_id == 36939) {
        @task_ids = ();
	my @spell_map = ([128, 130, 4971],
			 [16384, 131, 4972],
			 [32768, 132, 5032],
			 [2, 133, 4973],
			 [32, 134, 4974],
			 [8192, 135, 4975],
			 [4096, 136, 4976],
			 [64, 137, 5020],
			 [1024, 138, 4978],
			 [4, 139, 4977],
			 [8, 140, 4980],
			 [256, 157, 5018],
			 [16, 141, 4982],
			 [512, 142, 4979],
			 [1, 155, 5016],
			 [2048, 156, 5018]);
	$ret_id = 59907;
        check_map(\@spell_map, $ret_id);
    }

    # =====================================================================
    # Blessing rank-2 favor clickies that need engine actions no spell
    # effect can express. Their clickeffect ids are label spells only --
    # returning 1 here cancels the cast; the click branch still fires
    # because client_packet requires Click.Effect > 0.
    #   True Karanite Rod of Rainfall (976211, label 44031 "Karanite
    #     Rainfall"): starts real rain via quest::rain(1) -- there is no
    #     weather SPA in this spell set. The Favor of Karana task (700154)
    #     is credited HERE, not in global/spells/44031.pl: the click branch
    #     always cancels the cast, so the spell script's
    #     EVENT_SPELL_EFFECT_CLIENT never fires on a rod click.
    #   Innoruuk's Needle of Hatred (976214, label 44035 "Instill Hatred"):
    #     stokes hate like Innoruuk's blessing bundle {hate=>200} does --
    #     there is no usable hate-add spell effect.
    # =====================================================================
    if ($spell_id == 44031 && $item_id == 976211) {
        # The old legend, kept: this is a Stop Rain stick. The first cast stops
        # the rain; a second Stop Rain cast on the caster's own stillness brings
        # it back. A click on a dry sky ALWAYS brings rain, legend or not.
        my %rain_steps = (30  => 2,   # Everfrost
                          279 => 3,   # Abysmal Sea
                          224 => 4,   # Gunthak
                          68  => 5,   # Butcherblock
                          175 => 6,   # Scarlet Desert
                          202 => 7);  # Plane of Knowledge
        if ($zone->IsRaining()) {
            quest::rain(0);
            $client->SetBucket("karanite-rain-stilled", 1);
            $client->Message(15, "The Rod murmurs, and the rain stops falling.");
        } else {
            my $twice_stilled = $client->GetBucket("karanite-rain-stilled");
            $client->SetBucket("karanite-rain-stilled", 0);
            quest::rain(1);
            if ($twice_stilled) {
                $client->Message(15, "Twice-stilled, the sky remembers how to rain: rain begins to fall across the land.");
            } else {
                $client->Message(15, "The Rod calls the clouds: rain begins to fall across the land.");
            }
            my $zone_id = $client->GetZoneID();
            if ($client->IsTaskActive(700154) && exists $rain_steps{$zone_id}) {
                $client->UpdateTaskActivity(700154, $rain_steps{$zone_id}, 1);
                $client->Message(4, "Rain begins to fall. Karana's blessing spreads across the land.");
            }
        }
        return 1;
    }
    if ($spell_id == 44035 && $item_id == 976214) {
        my $target = $client->GetTarget();
        if (!$target || !$target->IsNPC()) {
            $client->Message(15, "The Needle thirsts for a soul that can hate you back.");
            return 1;
        }
        # The Favor of Innoruuk (700145) 'bring hatred' / 'light the Flame'
        # steps are SpeakWith activities, so the engine only auto-credits
        # them when you hail the target. The quest text (Alla 4828) asks
        # for the Needle click instead, so credit the matching step here;
        # IsTaskActivityActive keeps the sequence honest and stops a later
        # hail from double-crediting it.
        if ($client->IsTaskActive(700145)) {
            my %INNORUUK_FAVOR_ACTIVITY = (
                344277 => 1,  # Lauren
                344278 => 2,  # Tyler
                344279 => 3,  # Rondor Sandskipper
                344280 => 4,  # Innoruuk's Flame
            );
            my $activity = $INNORUUK_FAVOR_ACTIVITY{$target->GetNPCTypeID()};
            if ($activity && $client->IsTaskActivityActive(700145, $activity)) {
                $client->UpdateTaskActivity(700145, $activity, 1);
            }
        }
        $target->AddToHateList($client, 200);
        $client->Message(15, "The Needle drinks deep: your target's hatred turns upon you.");
        return 1;
    }

    # =====================================================================
    # Quellious Rank II favor: Wand of Tranquility (976213, click spell 1541).
    # Wake of Tranquility is a level-1 AE pacify; it cannot touch the level
    # 55/70/75 NPCs of task 700181, so a click used to do nothing visible.
    # Alla 4832 is explicit: "just target them, click 'em". Credit the
    # matching SpeakWith activity on the click itself, leaving the cast
    # intact (no early return, like the Rodcet heal below). The activity
    # guard prevents double-credit with the engine's automatic hail credit
    # (zone/client.cpp:2822). Dialogue is from Alla 4832.
    # =====================================================================
    if ($spell_id == 1541 && $item_id == 976213 && $client->IsTaskActive(700181)) {
        my $target = $client->GetTarget();
        if ($target && $target->IsNPC()) {
            my $type = $target->GetNPCTypeID();
            my ($activity, @lines);
            if ($type == 600156) {           # Nettle Higglesbury
                $activity = 1;
                @lines = (
                    "Nettle Higglesbury says, 'Is...is that pie I smell?'",
                    "Nettle Higglesbury says, \"I'm getting a little hungry here, how about all of you?\""
                );
            }
            elsif ($type == 394020) {        # Atler Flamejabber
                $activity = 3;
                @lines = (
                    "Atler Flamejabber says, 'Well, I suppose my demands are awfully self-centered. Maybe if they get done with the items that affect everyone they can get to me.....'",
                    "Atler Flamejabber says, 'I'll write a letter I suppose.'"
                );
            }
            elsif ($type == 600157) {        # a drunken Fordel miscreant
                $activity = 4;
                @lines = (
                    "a drunken Fordel miscreant says, \"M'tired.\"",
                    "a drunken Fordel miscreant says, 'Food would be good. I'll go get some.'"
                );
            }
            elsif ($type == 600158) {        # a drunken Midst miscreant
                $activity = 5;
                @lines = (
                    "a drunken Midst miscreant says, 'Me too. Hungry'",
                    "a drunken Midst miscreant says, 'Yeah, eggs. Maybe some potatoes.'"
                );
            }
            if ($activity) {
                foreach my $line (@lines) {
                    $entity_list->MessageClose($target, 1, 100, 4, $line);
                }
                if ($client->IsTaskActivityActive(700181, $activity)) {
                    $client->UpdateTaskActivity(700181, $activity, 1);
                    $target->Depop() if $type != 600156;   # Alla: they wander off
                }
            }
        }
    }

    # =====================================================================
    # Rodcet Nife Rank II favor: Minor Trinket of Rodcet Nife (976216).
    # Its click casts Light Healing (17) on the target. The task used to
    # credit only on hailing the wounded creature (SpeakWith activity),
    # which did not read the way the quest text reads -- players are told
    # to zap the creatures with the trinket they were given. Credit the
    # matching wounded-creature activity here as well, in addition to the
    # heal itself (no early return, so the heal still lands). Both paths
    # are guarded by IsTaskActivityActive, so clicking AND hailing cannot
    # double-credit the same step.
    # =====================================================================
    if ($item_id == 976216 && $client->IsTaskActive(700199)) {
        my $target = $client->GetTarget();
        if ($target && $target->IsNPC()) {
            my %WOUNDED_ACTIVITY = (
                344250 => 1, 344251 => 2, 344252 => 3, 344253 => 4, 344254 => 5,
                344255 => 6, 344256 => 7, 344257 => 8, 344258 => 9, 344259 => 10,
            );
            my $activity = $WOUNDED_ACTIVITY{$target->GetNPCTypeID()};
            if ($activity && $client->IsTaskActivityActive(700199, $activity)) {
                $client->UpdateTaskActivity(700199, $activity, 1);
                $client->Message(4, "The trinket's light closes the creature's wounds.");
            }
        }
    }

    # =====================================================================
    # Bertoxxulous Rank II favor: the five plague jars (976225-976229).
    # v295/v297 pointed them at Blessing: Disease (44014), a 40-point
    # instant nuke plus a 36/tick DoT that one-shot the 30 hp level-1 hosts.
    # The jars now cast their stock Culling Fever spells (17647/17648/17650/
    # 17649/17651: unresistable, no damage, SE_CHA +1 flavor), so the host
    # survives. Credit the matching 700100 'Infect ...' activity when the
    # right jar is clicked on the right target; IsTaskActivityActive keeps
    # the sequential steps (and the existing SpeakWith auto-credit) honest.
    # =====================================================================
    if ($client->IsTaskActive(700100)) {
        my %BERT_PLAGUE_TARGET = (
            344230 => 1,  344231 => 2,  344232 => 3,  344233 => 4,  344234 => 5,
            344235 => 7,  344236 => 8,  344237 => 9,
            344238 => 11, 344239 => 12, 344240 => 14, 344241 => 15, 344242 => 17,
        );
        # activity => [jar item id, its Culling Fever click spell id]
        my %BERT_PLAGUE_JAR = (
            1  => [976225, 17647], 2  => [976225, 17647], 3  => [976225, 17647],
            4  => [976225, 17647], 5  => [976225, 17647],
            7  => [976226, 17648], 8  => [976226, 17648], 9  => [976226, 17648],
            11 => [976227, 17650], 12 => [976227, 17650],
            14 => [976228, 17649], 15 => [976228, 17649],
            17 => [976229, 17651],
        );
        my $bert_target = $client->GetTarget();
        my $bert_activity = ($bert_target && $bert_target->IsNPC())
            ? $BERT_PLAGUE_TARGET{$bert_target->GetNPCTypeID()} : undef;
        if ($bert_activity && $client->IsTaskActivityActive(700100, $bert_activity)) {
            my $bert_jar = $BERT_PLAGUE_JAR{$bert_activity};
            if ($bert_jar
                && $item_id == $bert_jar->[0]
                && $spell_id == $bert_jar->[1]) {
                $client->UpdateTaskActivity(700100, $bert_activity, 1);
            }
        }
    }
    # =====================================================================
    # Cazic-Thule Rank II favor: the three fear wands (976222-976224).
    # The task's 'Use the Wand ... on ...' steps are SpeakWith activities, so
    # the engine auto-credits hailing the target. Also credit the matching
    # activity when the right wand is clicked on the target -- that is what
    # the step text asks for. IsTaskActivityActive keeps the sequence honest
    # and stops the hail path from double-crediting the same step.
    # =====================================================================
    if ($client->IsTaskActive(700118)
        && ($item_id == 976222 || $item_id == 976223 || $item_id == 976224)) {
        my %CAZIC_FAVOR_ACTIVITY = (
            344260 => 1, 344261 => 2, 344262 => 3, 344263 => 4,
            344316 => 5, 344264 => 6, 344265 => 7,
        );
        my $cazic_target = $client->GetTarget();
        my $cazic_activity = ($cazic_target && $cazic_target->IsNPC())
            ? $CAZIC_FAVOR_ACTIVITY{$cazic_target->GetNPCTypeID()} : undef;
        # Activities 1-4 name their wand; the Qeynos court (5-7) takes any.
        my %CAZIC_WAND = (976222 => [1, 2], 976223 => [3], 976224 => [4]);
        if ($cazic_activity && $client->IsTaskActivityActive(700118, $cazic_activity)) {
            my $wand_ok = $cazic_activity >= 5;
            if (!$wand_ok && exists $CAZIC_WAND{$item_id}) {
                $wand_ok = (grep { $_ == $cazic_activity } @{$CAZIC_WAND{$item_id}}) ? 1 : 0;
            }
            $client->UpdateTaskActivity(700118, $cazic_activity, 1) if $wand_ok;
        }
    }
}

sub EVENT_TASKACCEPTED {
    my @god_spell_tasks = (78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97,
	    		   110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125,
			   126, 127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141,
			   142, 155, 156, 157);
    if (grep { $_ == $task_id } @god_spell_tasks) {
        $client->UpdateTaskActivity($task_id, 0, 1);
    }
}

sub EVENT_CAST_ON {
    # Define groups of mutually exclusive spells
    my %exclusive_groups = (
        'elemental_forms' => [
            2789, 2790, 2791, 2792, 2793, 2794, 2795, 2796, 2797, 2798, 2799, 2800,
            38329, 38330, 38331, 38333, 38334, 38335, 38336, 38337, 38338, 38340, 38341, 38342
        ],
        'pyromancy' => [8406, 8407, 8408],
        'cryomancy' => [11103, 11104, 11105]
    );
    
    foreach my $group_name (keys %exclusive_groups) {
        my $spell_group = $exclusive_groups{$group_name};
        
        if (grep { $_ == $spell_id } @$spell_group) {
            foreach my $id (@$spell_group) {
                next if $id == $spell_id; 
                $client->BuffFadeBySpellID($id);
            }
            last;
        }
    }

    if ($caster_id && $spell) {
        my @global_buffs = (43002, 43003, 43004, 43005, 43006, 43007, 43008, 17779, 36845, 36853, 36856, 36883, 36884);
        
        if (!(grep { $_ == $spell_id } @global_buffs) && 
            $caster_id == $client->GetID() && 
            $spell->GetBuffDuration() > 0) {
            
            plugin::dispatch_popup("self_buff", $client);
        }
    }
}

sub EVENT_CAST_BEGIN {
    if ($spell_id == 2931 && $zoneid != 159) {
        $client->Message(289, "This may only be used inside Sanctus Seru.");
        $client->InterruptSpell();
        return 1;
    }
}

sub EVENT_SAY {
    # Cross-Class AA Training - view all tome credit balances
    if ($text =~ /^#myaacredits$/i) {
        if (defined &plugin::ShowAllAACredits) {
            plugin::ShowAllAACredits($client);
        }
        return;
    }

    if ($client->GetGM()) {
        if ($text=~/#awardtitle\s*(.*)/i) {
            $client->Message(13, "Disregard the command not recognized error.");
            my $arguments = $1; # Captures everything after #awardtitle
            
            my $tar_client = $client->GetTarget();
            if ($tar_client && $tar_client->IsClient()) {
                $tar_client = $tar_client->CastToClient();
            } else {
                return;
            }

            # Validate that there is exactly one argument which is a number
            if ($arguments =~ /^\s*(\d+)\s*$/) {
                my $number = $1; # Captures the number
                # Proceed with awarding the title using $number
                    
                $client->Message(13, "Awarding TitleSet $number to " . $tar_client->GetName());
                plugin::AddTitleFlag($number, $tar_client->CastToClient());
                plugin::CommonCharacterUpdate($tar_client->CastToClient());
                $tar_client->Signal(1);
            } else {
                $client->Message(13, "Invalid input. Please provide a single numeric argument.");
            }
          } elsif ($text=~/#setbucket\s+(\S+)(?:\s+(\d))?/i) {
            my ($flag, $number) = ($1, $2 // 1);  # Default $number to 1 if not provided
            my $tar_client = $client->GetTarget();
            if ($tar_client && $tar_client->IsClient()) {
               $tar_client = $tar_client->CastToClient();
            } else {
                return;
            }
            if ($number >= 0 && $number <= 9) {
                my $client_name = $tar_client->GetCleanName();
                $tar_client->SetBucket("$flag", "$number");
                $tar_client->Message(4, "You completed a quest!");
                $client->Message(4, "Writing to acct ID=".$tar_client->AccountID());
                $client->Message(4, "Writing to char ID=".$tar_client->CharacterID());
                $client->Message(4, "'$flag' bucket set to '$number' for $client_name.");
            } else {
                $client->Message(13, "Invalid number. Please provide a number between 0 and 9.");
            }
        } elsif ($text=~/^#progression\b\s*(.*)$/i) {
            # GM progression support tool (NMS_progression_utils)
            $client->Message(13, "Disregard the command not recognized error.");
            plugin::ProgressionCommand($client, $1);
        } elsif ($text=~/#setpopflag\s+(\S+)(?:\s+(\d))?/i) {
            my ($flag, $number) = ($1, $2 // 1);  # Default $number to 1 if not provided

            my $tar_client = $client->GetTarget();
            if ($tar_client && $tar_client->IsClient()) {
                $tar_client = $tar_client->CastToClient();
            } else {
                return;
            }

            if ($number >= 0 && $number <= 9) {
                my $client_name = $tar_client->GetCleanName();
                $tar_client->SetAccountBucket("pop.flags.$flag", "$number");
                $tar_client->Message(4, "You receive a character flag!");
                $client->Message(4, "'$flag' flag set to '$number' for $client_name.");
            } else {
                $client->Message(13, "Invalid number. Please provide a number between 0 and 9.");
            }
        } elsif ($text=~/#resetpopflags/i) {
            my $tar_client = $client->GetTarget();
            if ($tar_client && $tar_client->IsClient()) {
                $tar_client = $tar_client->CastToClient();
            } else {
                return;
            }

            my @zoneflags = POPZoneFlags();
            foreach my $zoneflag (@zoneflags) {
                $tar_client->ClearZoneFlag($zoneflag);
            }
    
            my $client_name = $tar_client->GetCleanName();
            $tar_client->DeleteAccountBucket("pop");
            $tar_client->Message(4, "Your Planes of Power flags have been reset.");
            $client->Message(4, "Planes of Power flags reset for $client_name.");
        } elsif ($text=~/#pop/i) {
            my @flags = POPFlags();
            my $tar_client = $client->GetTarget() ? $client->GetTarget() : $client;
	    my $client_name = $tar_client->GetCleanName();
            if ($tar_client && $tar_client->IsClient()) {
                $tar_client = $tar_client->CastToClient();
            } else {
                return;
            }
            quest::message(315, "Target's Planes of Power flags are as follows:");

            foreach my $flag (sort {$a cmp $b} @flags) {
                my $current_value = $tar_client->GetAccountBucket("pop.flags.$flag");
                if ($current_value eq "") {
                    $current_value = 0;
                    #resetpopf
                }

                $flag =~ s/pop\.flags\.//ig;

                quest::message(315, "Flag: $flag Current: $current_value");
            }
        }
    }
}


sub POPFlags {
	my @flags = (
		"aerin",
		"adler",
		"agnarr",
		"arbitor",
		"arlyxir",
		"askr",
		"behemoth",
		"bertox",
		"codecay",
		"coirnav",
		"construct",
		"dresolik",
		"elder",
		"faye",
		"fennin",
		"garn",
		"grummus",
		"hedge",
		"jiva",
		"karana",
		"librarian",
		"maelin",
		"marr",
		"mavuin",
		"newleaf",
		"poxbourne",
		"rallos",
		"rathe",
		"saryrn",
		"shadyglade",
		"story",
		"tallon",
		"terris",
	 	"tribunal",
		"trell",
		"vallon",
	  	"valor",
		"xanamech"
	);

 	return @flags;
}

sub POPZoneFlags {
    my @zoneflags = (
        200,
        207,
        208,
        209,
        210,
        211,
        212,
        214,
        215,
        216,
        217,
        218,
        219,
        220,
        221,
        222,
        223
    );

    return @zoneflags;
}

sub EVENT_TIMER {
    if ($timer eq "DayNightTimer") {
        UpdateDayNightCycle($zonesn, $instanceid, $zonetime);
    }

    # The TutorialRingCheck poll is gone; stop any timer a pre-fix session left
    # running (it fires every 2 s and has nothing left to do).
    if ($timer eq "TutorialRingCheck") {
        quest::stoptimer("TutorialRingCheck");
    }
}

sub IsDayNightZone {
    my $zone = shift;
    return ($zone eq 'commons' || $zone eq 'everfrost' || $zone eq 'kithicor' || 
            $zone eq 'lakerathe' || $zone eq 'lfaydark' || $zone eq 'northkarana' || 
            $zone eq 'qey2hh1' || $zone eq 'rathemtn' || $zone eq 'highpass' || 
            $zone eq 'southkarana' || $zone eq 'eastwastes' || $zone eq 'burningwood' || 
            $zone eq 'oggok');
}

sub UpdateDayNightCycle {
    my ($zone, $instance, $time) = @_;
    if ($zone eq 'commons' || $zone eq 'everfrost' || $zone eq 'kithicor' || 
        $zone eq 'lakerathe' || $zone eq 'lfaydark' || $zone eq 'northkarana' || 
        $zone eq 'qey2hh1' || $zone eq 'rathemtn' || $zone eq 'highpass' || 
        $zone eq 'southkarana' || $zone eq 'eastwastes')
    {
        if ($time < 600 || $time > 1999) {
            quest::spawn_condition($zone, $instance, 2, 0);
            quest::spawn_condition($zone, $instance, 1, 1);
        } else {
            quest::spawn_condition($zone, $instance, 2, 1);
            quest::spawn_condition($zone, $instance, 1, 0);
        }
    }
    elsif ($zone eq 'burningwood')
    {
        if ($time < 100 || $time > 1299) {
            quest::spawn_condition($zone, $instance, 2, 0);
        } else {
            quest::spawn_condition($zone, $instance, 2, 1);
        }
    }
    elsif ($zone eq 'oggok')
    {
        if ($time < 800 || $time > 1199) {
            quest::spawn_condition($zone, $instance, 2, 0);
            quest::spawn_condition($zone, $instance, 1, 1);
        } else {
            quest::spawn_condition($zone, $instance, 2, 1);
            quest::spawn_condition($zone, $instance, 1, 0);
        }
    }
}

# Prophecy of Ro: auto-assign "Saga Skins" (task 3000) when one of the nine
# saga skins (items 88069-88077) is first looted. The task then tracks the loot
# steps natively; Grand Librarian Maelin handles the hand-ins.
sub EVENT_LOOT {
    if ($looted_id >= 88069 && $looted_id <= 88077) {
        if (!quest::istaskcompleted(3000)) {
            if (!quest::istaskactive(3000)) {
                quest::assigntask(3000);
                $client->Message(15, "The strange markings on the skin intrigue you. Grand Librarian Maelin in the Plane of Knowledge may be able to translate them.");
            }
            # credit the loot directly: the first skin is looted in the same
            # event the task is assigned, so native loot tracking may miss it.
            $client->UpdateTaskActivity(3000, $looted_id - 88069, 1);
        }
    }
}

# ---------------------------------------------------------------------------
# Script windows opened without an NPC owner: currently the EQTT marketplace
# that /marketplace (or the Storeline button) opens in any zone. The zone's
# marketplace handler hides the stock window and fires kind 99 here; clicks on
# the resulting window come back as normal EVENT_NMS_WINDOW clicks.
# ---------------------------------------------------------------------------
sub EVENT_NMS_WINDOW {
    return unless defined $nms_kind;

    if ($nms_kind == 99) {
        plugin::market_open(undef, $client);
        return;
    }

    plugin::market_on_window($client, {
        window_id => $nms_window_id,
        kind      => $nms_kind,
        action    => $nms_action,
        value     => $nms_value,
        text      => $nms_text,
    });
}
