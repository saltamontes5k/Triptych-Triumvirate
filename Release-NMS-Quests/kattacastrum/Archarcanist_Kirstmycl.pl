# Archarcanist Kirstmycl - Katta Castrum portal activation (tasks 600221-600223).
#
# Fork fix (FORK_FIXES.md F73). This NPC had quest globals switched off in the
# release database (npc_types.qglobal = 0), so %qglobals was empty in its events;
# the fork SQL for F123 switches them on.
# - The portal stage is a per-character data bucket ($client->SetBucket /
#   GetBucket, keyed by character id), so finishing a set moves only that
#   character forward; later characters are no longer told "You already walk
#   that path". The old server-wide stage bucket and the portal_task quest
#   global are no longer read.
# - Key progress is the portal task's own: each key is a Deliver step. Only
#   keys the task credits in a trade are taken; any other item (a key already
#   delivered, another set's key) goes back through the server's hand-in
#   return, charges intact.
# - In the release task rows every key step needs only the opening step, so all
#   keys unlock together and can be brought in any order, and the return step
#   needs only the last key (or the Shissar kills). The stage therefore advances
#   only when every key step is done, the Shissar kill goal is met where the
#   task has one, and the return step is active (fork fix F73, second pass). A
#   stage that an earlier version advanced too early is left as it is: the
#   character finishes the task by bringing the rest of the keys.
#
# v639 key source (fork F73 follow-up): custom migration v639 spawns ten
# no-loot #Chaotic_Manifestation copies (npc 416900-416909, spawngroup 416900,
# spawn2 416900-416926) at the 27 Katta Castrum ziggurat points, so the
# existing key table awards every key these tasks require. Credit:
# Russianranger/Triptych-Triumvirate (fork tip d3b4e7162) for the portal
# activation work. The Wand of Portal Stabilization (32895) is still given for
# task 3, but this implementation does not require clicking it or standing on
# a portal pad: killing the manifestation at a ziggurat awards its keys. That
# is the documented simplification of the live proximity/wand/ambush quest.

my %PORTAL_TASK  = (0 => 600221, 1 => 600222, 2 => 600223);
my %PORTAL_FINAL = (0 => 10, 1 => 14, 2 => 11);
my %PORTAL_KEYS  = (0 => 9, 1 => 12, 2 => 9); # Deliver steps 1..N are the keys
my %PORTAL_KILLS = (1 => [13, 12], 2 => [10, 15]); # Shissar kill step and goal
my %PORTAL_KEY_ID = map { $_ => 1 } (32865 .. 32887, 32889 .. 32894);
my $PORTAL_STAGE = "kattacastrum_portal_stage";
my $PORTAL_WAND  = 32895;

sub portal_stage {
    my $stage = int($client->GetBucket($PORTAL_STAGE) || 0);
    # A character who finished sets while the stage was still server-wide
    # keeps their place: their own completed tasks carry them forward.
    while ($stage < 3 && quest::istaskcompleted($PORTAL_TASK{$stage})) {
        $stage++;
        $client->SetBucket($PORTAL_STAGE, $stage);
    }
    return $stage;
}

sub portal_open_message {
    my $set = shift;
    if ($set == 0) {
        quest::say("Excellent! You have collected all nine Sanctuary portal keys. The Sanctuary portals are now active!");
    } elsif ($set == 1) {
        quest::say("Wonderful! You have collected all twelve Dangerous Ground portal keys and defeated the shissars. The Dangerous Ground portals are now active!");
    } else {
        quest::say("Incredible! You have activated all the War Torn Portals! All of Katta Castrum's portals are now at your disposal!");
    }
}

sub keys_delivered {
    my $set = shift;
    my $done = 0;
    foreach my $step (1 .. $PORTAL_KEYS{$set}) {
        $done++ if quest::gettaskactivitydonecount($PORTAL_TASK{$set}, $step) >= 1;
    }
    return $done;
}

sub shissar_kills {
    my $set = shift;
    my $kill = $PORTAL_KILLS{$set} or return (0, 0);
    return (quest::gettaskactivitydonecount($PORTAL_TASK{$set}, $kill->[0]), $kill->[1]);
}

# True when the character has really finished the portal task: every key step
# done, the kill goal met (sets 1 and 2), and the return step active.
sub portal_task_ready {
    my $set = shift;
    my $task = $PORTAL_TASK{$set};
    return 0 unless quest::istaskactive($task);
    return 0 if keys_delivered($set) < $PORTAL_KEYS{$set};
    my ($kills, $goal) = shissar_kills($set);
    return 0 if $kills < $goal;
    return quest::istaskactivityactive($task, $PORTAL_FINAL{$set}) ? 1 : 0;
}

# Completes the portal task the player has finished and advances that
# player's own stage. Returns 1 if a task was completed.
sub finish_portal_task {
    foreach my $set (0 .. 2) {
        my $task = $PORTAL_TASK{$set};
        next unless portal_task_ready($set);
        quest::updatetaskactivity($task, $PORTAL_FINAL{$set}, 1);
        $client->SetBucket($PORTAL_STAGE, $set + 1);
        portal_open_message($set);
        return 1;
    }
    return 0;
}

sub portal_progress_message {
    foreach my $set (0 .. 2) {
        my $task = $PORTAL_TASK{$set};
        next unless quest::istaskactive($task);
        my $done = keys_delivered($set);
        my ($kills, $goal) = shissar_kills($set);
        if ($done < $PORTAL_KEYS{$set}) {
            quest::say("I count " . $done . " of " . $PORTAL_KEYS{$set} . " keys. Bring me the rest, in any order.");
        } elsif ($kills < $goal) {
            quest::say("You have all the keys. Defeat the shissar guardians (" . $kills . " of " . $goal . ") and return to me.");
        }
        return;
    }
}

sub EVENT_SAY {
    my $stage = portal_stage();
    if ($text =~ /Hail/i) {
        return if finish_portal_task();
        if ($stage == 0) {
            quest::say("Hail, traveler. The portals of Katta Castrum are sealed. I am Archarcanist Kirstmycl. Say 'Give me instructions' to begin your task.");
        } elsif ($stage == 1) {
            quest::say("You have activated the Sanctuary portals! Say 'The next set?' when you are ready for the next challenge.");
        } elsif ($stage == 2) {
            quest::say("The Dangerous Ground portals are now active. Say 'Instructions' for the final task.");
        } else {
            quest::say("All of Katta Castrum's portals are now at your disposal!");
        }
    } elsif ($text =~ /Give me instructions/i) {
        if ($stage == 0) {
            quest::assigntask(600221);
            quest::updatetaskactivity(600221, 0, 1);
            quest::say("You must collect nine portal keys from the ziggurats around Katta Castrum. Slay the Chaotic Manifestations that guard the ziggurats and their keys will appear in your hands. Return to me when you have all nine.");
        } else {
            quest::say("You already walk that path, traveler.");
        }
    } elsif ($text =~ /The next set\?/i) {
        if ($stage == 1) {
            quest::assigntask(600222);
            quest::updatetaskactivity(600222, 0, 1);
            quest::say("Good work on the Sanctuary portals. Now for the Dangerous Ground task. Collect twelve more keys and defeat twelve shissars. Return to me when complete.");
        } else {
            quest::say("One step at a time. Finish the Sanctuary portals first.");
        }
    } elsif ($text =~ /Instructions/i) {
        if ($stage == 2) {
            # One wand per player at a time (the old portal_wand global was
            # server-wide, so it would have armed only the first player).
            if ($client->CountItem($PORTAL_WAND)) {
                quest::say("Use the Wand of Portal Stabilization you carry at the ziggurats on the outer ring. Defeat the manifestations and collect the keys. Return to me when complete.");
            } else {
                quest::summonitem($PORTAL_WAND);
                quest::say("Take this Wand of Portal Stabilization. It has twenty charges of Stabilize Portal. Use it at the ziggurats on the outer ring. Defeat the manifestations and collect the keys. Return to me when complete.");
            }
            quest::assigntask(600223);
            quest::updatetaskactivity(600223, 0, 1);
        } else {
            quest::say("You are not yet ready for the War Torn Portals.");
        }
    }
}

sub EVENT_ITEM {
    # Take exactly the portal keys the task credited in this trade.
    my %credited;
    my $uncredited = 0;
    foreach my $inst ($item1_inst, $item2_inst, $item3_inst, $item4_inst) {
        next unless $inst && $PORTAL_KEY_ID{$inst->GetID()};
        if ($inst->GetTaskDeliveredCount() > 0) {
            $credited{$inst->GetID()} += $inst->GetTaskDeliveredCount();
        } else {
            $uncredited = 1;
        }
    }
    plugin::check_handin(\%itemcount, %credited) if %credited;

    if (!finish_portal_task()) {
        if (%credited) {
            portal_progress_message();
        } elsif ($uncredited) {
            quest::say("Your task does not call for that key, traveler. You may already have brought it, or it opens another set of portals.");
        }
    }
    # Anything not taken is handed back by the server.
}
