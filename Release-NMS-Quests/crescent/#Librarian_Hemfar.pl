# Librarian Hemfar - Crescent Reach
# The Serpent's Spine :: Charm of Lore (artifact turn-ins) + library dialogue
# Charm: Serpent Seeker's Charm of Lore (53505; the item upgrade roll can make it
# the Enchanted 1053505 or Legendary 2053505)
# Artifacts: 58715-58750 and 58767 (37 items from across the expansion)
# NMS: keeps the full in-script charm/artifact system (the reconstruction's
# plugin::achievement_lore_* calls reference a plugin its repo does not ship)
# and adds the mesa savage-beast hint from the reconstructed 394227.pl.
#
# Fork fix (FORK_FIXES.md F05). This NPC had quest globals switched off in the
# release database (npc_types.qglobal = 0), so %qglobals was empty in its events;
# the fork SQL for F123 switches them on.
# The Charm of Lore state is per character and now lives in character data
# buckets; an older charm_of_lore global is still honoured where quest globals
# are switched on. Artifacts are only taken from an enrolled player, each
# distinct artifact counts once, and anything not taken goes back through the
# server's hand-in return.
#
# Second pass (F05/F131, after review):
# - The ledger (charm_of_lore_artifacts) is the count: the Cartographer title and
#   the charm's power (global/items/CHRMSerpentSeeker.lua) both read it.
# - The charm is a fixed summon, and any tier of it counts as having one, so
#   asking for aid again does not hand out more charms.
# - Task 3666 listed all 37 artifacts as steps in a fixed order, but the server
#   loads 20 steps per task, so it finished at the 20th artifact and could not
#   credit an artifact brought out of order. The fork migration (core 9334,
#   utils/sql/fork/2026_12_17_charm_of_lore_task.sql) keeps the first 19
#   artifacts as their own steps, all open at once, and makes step 19 one
#   script-counted step for the last 18; it then sets the global bucket
#   nms_fork:charm_of_lore_tasks to "grouped". lore_reconcile brings the task in
#   line with the ledger, so earlier turn-ins count once the player talks to
#   Hemfar again.

my @LORE_IDS = (58715 .. 58750, 58767);           # ledger and task order
my %LORE_ARTIFACT = map { $_ => 1 } @LORE_IDS;
my $LORE_CHARM = 53505;
my @LORE_CHARMS = (53505, 1053505, 2053505);      # base, Enchanted, Legendary
my $LORE_TASK = 3666;
my $LORE_GROUP_ACT = 19;                          # the last 18 artifacts, once grouped

sub lore_has_charm {
  my $have = 0;
  $have += $client->CountItem($_) foreach @LORE_CHARMS;
  return $have;
}

# Brings task 3666 in line with the ledger. Steps 0-18 are one artifact each in
# both task shapes; step 19 is artifact 58734 alone until the task is grouped,
# then the count of the last 18 artifacts.
sub lore_reconcile {
  my $seen = shift;
  return unless quest::istaskactive($LORE_TASK);
  my $grouped = quest::get_data("nms_fork:charm_of_lore_tasks") eq "grouped";
  my $group = 0;
  foreach my $i (0 .. $#LORE_IDS) {
    next unless $seen->{$LORE_IDS[$i]};
    if ($i >= $LORE_GROUP_ACT) {
      $group++ if $grouped || $i == $LORE_GROUP_ACT;
      next;
    }
    quest::updatetaskactivity($LORE_TASK, $i, 1) if quest::istaskactivityactive($LORE_TASK, $i);
  }
  my $done = quest::gettaskactivitydonecount($LORE_TASK, $LORE_GROUP_ACT);
  if ($group > $done && quest::istaskactivityactive($LORE_TASK, $LORE_GROUP_ACT)) {
    quest::updatetaskactivity($LORE_TASK, $LORE_GROUP_ACT, $group - $done);
  }
}

sub lore_enrolled {
  return $client->GetBucket("charm_of_lore") ne "" || defined($qglobals{charm_of_lore});
}

# Distinct artifact ids this character has turned in.
sub lore_seen {
  return map { $_ => 1 } grep { /^\d+$/ } split(/,/, $client->GetBucket("charm_of_lore_artifacts"));
}

# A count kept in the old global has no ids behind it, so it is a floor, never added to.
sub lore_count {
  my $seen = shift;
  my $legacy = $qglobals{charm_of_lore_count} || 0;
  my $count = scalar(keys %{$seen});
  return $count > $legacy ? $count : $legacy;
}

sub EVENT_SAY {
  if ($text=~/hail/i) {
    # Mesa: Soothe the Savage Beast? Native SpeakWith owns progression.
    if (quest::istaskactivityactive(3040418, 1)) {
      quest::say("Naeema may know which substance can calm those giants.");
    }
    if (quest::istaskactivityactive(505746, 0)) { #Getting to Know You: The City Charter
      quest::say("Ah, yes. Mystrana told me you would be stopping by. Head upstairs and grab a copy of the Charter. My staff just finished scribing a new set. We can hardly keep up with the number of new faces who need to learn about our fine city!");
    }
    else {
      quest::say("Vasha, friend. I am the second-born of Keikolin the Enlightened, the most knowledgeable dragon of the Six. I am to aid in the education of drakkin and all who choose to enlighten their minds. I am a collector of artifacts and one of the founders of the Written Word and the Wanderlust Guild so we may learn from books and life. I have a unique gift that you may partake in if you [" . quest::saylink("aid") . "] in my work. Or you may simply ask me what [" . quest::saylink("lore") . "] I have gathered from artifacts in these lands.");
    }
  }
  if ($text=~/aid/i) {
    quest::say("Yes, indeed. I have been given a sight-gift from Lady Keikolin. In many artifacts I can see within them and through the eyes of those they belonged to. It allows me to create a history that will become part of this library. Should you find any artifacts in the surrounding lands, bring them to me and I shall reward you and be able to add to the [" . quest::saylink("volumes") . "] of our great library.");
    if (!lore_enrolled()) {
      unless ($client->can("TrySetBucket") && $client->TrySetBucket("charm_of_lore", "1")) {
        quest::say("I could not record your enrolment. Please try again.");
        return;
      }
      quest::say("Take this charm, $name. As you bring me artifacts from across the Serpent's Spine, it will grow in power.");
      quest::emote("carefully presses a warm, humming charm into your hand.");
      quest::summonfixeditem($LORE_CHARM); # Serpent Seeker's Charm of Lore
    }
    elsif (!lore_has_charm()) {
      quest::say("Lost your charm, $name? Take another. The histories you have brought me are kept in my volumes, not in the charm.");
      quest::summonfixeditem($LORE_CHARM);
    }
    if (!quest::istaskactive($LORE_TASK) && !quest::istaskcompleted($LORE_TASK)) {
      quest::assigntask($LORE_TASK);
    }
    my %seen = lore_seen();
    lore_reconcile(\%seen);
  }
  if ($text=~/lore/i) {
    quest::say("I've received artifacts from these lands and have information about them available. If you have an artifact that you would like information about, please give it to me. Otherwise, I can share from the library I've begun.");
  }
  if ($text=~/volumes/i) {
    quest::say("There are many creatures present and past that lived in these mountains, including the ogres that once lived in this very city. What exactly happened to them and their kind is somewhat of a mystery, but given time and the right artifacts, we shall learn more. I can reward you if you bring artifacts to me. Then, you may ask what [" . quest::saylink("lore") . "] and legend is available as people bring me artifacts and I can share the history with you when it is scribed.");
  }
  if ($text=~/charm/i) {
    if (lore_enrolled()) {
      my %seen = lore_seen();
      my $count = lore_count(\%seen);
      quest::say("Your Charm of Lore has absorbed $count artifact" . ($count == 1 ? "" : "s") . " so far. Bring me more and it will grow stronger.");
    }
    else {
      quest::say("Ask me about how you may [" . quest::saylink("aid") . "] me, and I will entrust you with a Charm of Lore.");
    }
  }
}

sub EVENT_SIGNAL {
  quest::settimer("enot", 4);
}

sub EVENT_TIMER {
  quest::stoptimer("enot");
  my $random = int(rand(100));
  if ($random > 60) {
    quest::say("Hello to you, Enot! I actually just got it in today. Here you go. I hope you find the information you're looking for.");
    quest::signalwith(394209, 1);
  }
  else {
    quest::say("Hello, Enot! I'm sorry but I haven't been able to find that tome yet. My assistants and I are still searching! I will let you know as soon as I find it.");
    quest::signalwith(394209, 2);
  }
}

sub EVENT_ITEM {
  my @offered = sort { $a <=> $b } grep { $LORE_ARTIFACT{$_} } keys %itemcount;
  if (@offered && !lore_enrolled()) {
    # Nothing is taken before enrolment; the server hands the artifacts back.
    quest::say("Ask me how you may [" . quest::saylink("aid") . "] in my work first, $name, and then I will gladly take your artifacts.");
  }
  elsif (@offered) {
    my %seen = lore_seen();
    my $before = lore_count(\%seen);
    my $added = 0;
    foreach my $artifact (@offered) {
      if ($seen{$artifact}) {
        quest::say("I have already scribed the story of that artifact, $name. Keep it.");
        next;
      }
      next unless ($itemcount{$artifact} || 0) > 0;
      # Persist the receipt before the native hand-in can take the item.
      # On a relog, [aid] can reconcile an interrupted task update.
      my $receipt = join(",", sort { $a <=> $b } (keys %seen, $artifact));
      unless ($client->can("TrySetBucket") && $client->TrySetBucket("charm_of_lore_artifacts", $receipt)) {
        quest::say("I cannot record that artifact. Keep it and try again later.");
        last;
      }
      unless (plugin::check_handin(\%itemcount, $artifact => 1)) {
        $client->TrySetBucket("charm_of_lore_artifacts", join(",", sort { $a <=> $b } keys %seen));
        last;
      }
      $seen{$artifact} = 1;
      $added++;
      quest::say("Well done, $name! This is a treasure. Your keen eye will put another volume on the shelf of our library!");
      quest::emote("holds the item tightly as his eyelids flutter and close. He runs a hand over the artifact and then slowly opens his eyes. 'This has quite a story to tell. I shall scribe it.'");
      $client->AddLevelBasedExp(5, 0);
    }
    if ($added) {
      lore_reconcile(\%seen);
      my $count = lore_count(\%seen);
      if (int($count / 5) > int($before / 5)) {
        quest::say("Your Charm of Lore pulses warmly as the history it holds deepens.");
      }
      if ($count >= 37 && !quest::checktitle(4102)) {
        quest::enabletitle(4102);
        quest::say("Incredible, $name! Every relic of the Serpent's Spine now has its volume on our shelves. The Guild would name you a Cartographer for this.");
        quest::emote("presses a freshly inked map into your hands and bows deeply.");
      }
    }
  }
  plugin::return_items(\%itemcount);
}
