# Atler Flamejabber - West Freeport (blessing task 700181, Quellious' Favor)
# The blessing-side twin of the Crescent Reach original (task 600220).
# Hail complaints rotate through the canonical Alla 4832 lines. The wand-click
# lines ("Well, I suppose my demands..." / "I'll write a letter I suppose.")
# are emitted by the click handler in global/global_player.pl.

my @COMPLAINTS = (
    "These councilmembers are too lazy to address my issues! Let's see them ignore me now!",
    "Whose idea was it to put elevators in here when ramps or stairs work just fine?",
    "No one in this city wants to do anything with me. Fix it!",
    "The bakers burned some bread and the whole place smells awful now. They should be fired!",
    "The council's still conducting their business after all my shouting. Was I not communicating my points clearly?",
);

sub EVENT_SAY {
  if ($text=~/hail/i) {
    if (quest::istaskactive(700181)) {
      my $i = $client->GetBucket('bless-quell-atler-hail') || 0;
      quest::say($COMPLAINTS[$i % scalar(@COMPLAINTS)]);
      $client->SetBucket('bless-quell-atler-hail', $i + 1);
      quest::say("Only the Tranquil can show them peace. The Avatar of Quellious waits in the Plane of Tranquility, and her wand will quiet the loudest of them. Go with patience, $name.");
    }
    else {
      quest::say("Beautiful, isn't it? I don't get out much, but when I do, I try to mend what's broken. The [" . quest::saylink("quarrel") . "] between the Fordel and the Midst is one I cannot mend alone.");
    }
  }
  if ($text=~/quarrel/i) {
    quest::say("They make war with words - and worse. Only the Tranquil can show them peace. The Avatar of Quellious waits in the Plane of Tranquility, and her wand will quiet the loudest of them. Go with patience, $name.");
  }
}

sub EVENT_ITEM {
  plugin::return_items(\%itemcount);
}
