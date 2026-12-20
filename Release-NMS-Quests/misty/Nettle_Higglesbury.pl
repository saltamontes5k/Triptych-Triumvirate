# Nettle Higglesbury - Misty Thicket (zone 33; the zone 415 folder is a
# different Misty Thicket and has no Nettle spawn).
# The Serpent's Spine :: Peace and Understanding - Quellious' Favor (task 600220)
# + blessing task 700181 (Quellious' Favor, tree 210).
# Hail dialogue from Alla 4832. The wand-click lines ("Is...is that pie I
# smell?" / "I'm getting a little hungry here...") are emitted by the click
# handler in global/global_player.pl.

sub EVENT_SAY {
  if ($text=~/hail/i) {
    quest::say("Hello to you! Would you like to join our [" . quest::saylink("fight") . "] against the goblins?");
    if (quest::istaskactive(700181)) {
      quest::say("They slink in at night and ruin our crops! They attack our supplies of timber and honey! They..they smell bad! And I am going to put a stop to it!");
      quest::say("You carry the Avatar's wand? Then you've heard about the [" . quest::saylink("farmers") . "], haven't you? Sweeten them before you try anything brave.");
    }
  }
  if ($text=~/fight/i && !quest::istaskactive(700181)) {
    quest::say("They slink in at night and ruin our crops! They attack our supplies of timber and honey! They..they smell bad! And I am going to put a stop to it!");
  }
  if ($text=~/farmers/i) {
    quest::say("Ten of them, fuming over their ruined fields. They'd sooner swing a hoe at you than talk. But every one of them has a sweet tooth - a bit of strawberry-jumjum pie goes a long way.");
  }
  if ($text=~/Fordel/i || $text=~/Midst/i) {
    quest::say("They accuse each other of everything! 'Fordel, stop taking all the village idiots!' 'Quit sending your people over here then!' It never ends. If only someone could calm them down.");
  }
  if ($text=~/calm/i) {
    quest::say("The Tranquil, Quellious, is the only one who could. Her Avatar walks the Plane of Tranquility. Perhaps an outsider like you could ask for her favor.");
  }
}

sub EVENT_ITEM {
  plugin::return_items(\%itemcount);
}
