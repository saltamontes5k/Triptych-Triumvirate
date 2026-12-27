# The server looks this NPC up with ` turned into - (fork fix F122): this heritage script was #Osh`vir_the_Windspirit.pl,
# which never loaded, while ProjectEQ's eight-line stub under this name did.
# Osh`vir - Crescent Reach (Dragon's Grove)
# The Serpent's Spine :: Breath of Osh`vir, ranks 1-15.
# Ranks 1-13 are earned by quest: the shared "Strengthening the Blood" tasks
# 600500-600512, offered here at level 5*N while the character holds rank N-1.
# The rank is granted on [receive] after the kill task completes.
#   600264 Breath of Osh`vir XIV - Skull of Velosk (64103), Vergalid Mines
#   600265 Breath of Osh`vir XV  - Head of Kellet (64104), Valdeholm
# AA: 592 (first rank id 20026). Heritage: 2 (Osh`vir/Blue).

# Shared proving targets per rank: [creature display, count].
my @rank_proving = (
    ['moss vipers', 8],
    ['giant bog rats', 8],
    ['slashclaws', 10],
    ['Nokk dead', 10],
    ['Mucktail gnolls', 10],
    ['Stone Hive bixies', 12],
    ['rotwood treants', 12],
    ['ghostpack wolves', 12],
    ['moorwalkers', 12],
    ['sporali', 14],
    ['gnarl thorns', 14],
    ['hedge devils', 16],
    ['blightfire wanderers', 16],
);

my $line = {
  heritage => 2, first => 20026, aa => 592, xiv => 600264,
  14 => "You have improved Breath of Osh`vir 14 at a cost of 0 ability points. You receive the ability Breath of Osh`vir (level 14).",
  15 => "You have improved Breath of Osh`vir 15 at a cost of 0 ability points. You receive the ability Breath of Osh`vir (level 15). Ride the storm home, my child.",
};

sub EVENT_SAY {
  my $aa = $client->GetAA(20026);
  my $next = $aa + 1;
  if ($text=~/hail/i) {
    if ($client->GetDrakkinHeritage() != 2) {
      quest::say("A gust of wind scatters dead leaves at your feet. You are not of my sky, little one. The storms of Osh`vir answer another.");
    }
    elsif (($next == 14 || $next == 15) && quest::istaskcompleted($line->{xiv} + $next - 14)) {
      quest::say("Your trial is complete. Ask to [receive] the breath.");
    }
    elsif ($aa >= 13) {
      if (quest::istaskactive(600264) || quest::istaskactive(600265)
        || quest::istaskcompleted(600265)) {
        quest::say("The blue in your blood burns brighter each day, my child. Bring what I have asked, or fly.");
      }
      elsif ($client->GetLevel() >= 75 && $aa >= 14) {
        quest::say("One last trial remains to [complete] your calling. Kellet, Royal Guard Captain, hides behind the walls of Valdeholm. Bring me his head.");
      }
      elsif ($client->GetLevel() >= 70) {
        quest::say("You have fed the blue well, my child. Is it your wish to [strengthen] your calling as one of the blood of Osh`vir?");
      }
      else {
        quest::say("The sky remembers its own, my child.");
      }
    }
    elsif (quest::istaskactive(600499 + $next)) {
      quest::say("The wind will not wait forever, my child. Finish the proving.");
    }
    elsif (quest::istaskcompleted(600499 + $next) && $aa == $next - 1) {
      quest::say("The proving is done and the blood remembers. [Receive] the breath of Osh`vir, my child." );
    }
    elsif ($client->GetLevel() < 5 * $next) {
      quest::say("The wind favors patience, little one. Grow stronger, and return to me.");
    }
    else {
      quest::say("Vasha, my child of storms. Your breath is a breeze still, but storms begin small. Do you wish to [prove] your calling?");
    }
  }
  if ($text=~/prove/i && $client->GetDrakkinHeritage() == 2) {
    my $aa = $client->GetAA(20026);
    my $next = $aa + 1;
    if ($next <= 13 && $client->GetLevel() >= 5 * $next && !quest::istaskactive(600499 + $next) && !quest::istaskcompleted(600499 + $next)) {
      quest::say("Slay " . $rank_proving[$next - 1][1] . " " . $rank_proving[$next - 1][0] . " for your ancestor, and your breath of osh`vir will deepen. Return to me when the proving is done.");
      quest::assigntask(600499 + $next);
    }
  }
  if ($text=~/receive/i && plugin::drakkin_eligible($client, $line, $next)) {
    my $task = $next <= 13 ? 600499 + $next : $line->{xiv} + $next - 14;
    if (quest::istaskcompleted($task)) {
      plugin::drakkin_grant_rank($client, $line, $next, "You have improved Breath of Osh`vir to rank $next at a cost of 0 ability points.");
    }
  }
  if ($text=~/strengthen/i && plugin::drakkin_eligible($client, $line, 14)
      && !quest::istaskactive(600264) && !quest::istaskcompleted(600264)) {
    quest::say("In the Vergalid Mines crawls one called Velosk, who builds walls of bone to shut out the wind. Topple his craft. Bring me his skull, and your breath will howl like the mountain storm.");
    quest::assigntask(600264);
  }
  if ($text=~/complete|head/i && plugin::drakkin_eligible($client, $line, 15)
      && !quest::istaskactive(600265) && !quest::istaskcompleted(600265)) {
    quest::say("Kellet, Royal Guard Captain of Valdeholm, has earned my displeasure. Bring me his head and no blue in the world will stand against yours.");
    quest::assigntask(600265);
  }
}

sub EVENT_ITEM {
  plugin::drakkin_trade($client, $line, \%itemcount, $item1_inst, $item2_inst, $item3_inst, $item4_inst);
}
