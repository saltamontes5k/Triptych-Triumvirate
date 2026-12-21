sub EVENT_SAY {
	if ($text=~/hail/i) {
		#:: Removed mention of 'Also, remember to ask me later about a special Bardic Weapon' for Bard Epic 1.5
		quest::say("Good day to you. I am Walthin Fireweaver of the League of Antonican Bards. My friend Cyrissa and I are here while we deal in [Lambent stones] with the followers of Solusek Ro. If you are interested, Cyrissa and I also deal in [Lambent Armor] – the perfect armor for a Bard of standing.");
		# Bard Epic 1.5: all eight dragon prisms (or any one handed in below) starts the Kithicor crest search
		if (defined $qglobals{bard15} && $qglobals{bard15} == 4 &&
			plugin::check_hasitem($client, 77618) && plugin::check_hasitem($client, 77619) &&
			plugin::check_hasitem($client, 77620) && plugin::check_hasitem($client, 77621) &&
			plugin::check_hasitem($client, 77622) && plugin::check_hasitem($client, 77623) &&
			plugin::check_hasitem($client, 77624) && plugin::check_hasitem($client, 77625)) {
			quest::say("Thank Veeshan you're here! I discovered how to create the draconic prism! The secret has been here all along. One of the ancient crests of the temple was the key! It seems we are not the first bards to undertake the quest for the draconic prism. I'll explain later, but you must hurry, the crest has been stolen! Not a day ago it was here, so the thief can't have gotten far. You must find the thief and recover the crest $name!");
			quest::setglobal("bard15", 5, 5, "F");
		}
	}
	elsif ($text=~/dragons/i) {
		if (defined $qglobals{bard15} && $qglobals{bard15} >= 4 && plugin::check_hasitem($client, 77613)) {
			quest::say("Dragons are a fascinating species. I'm currently researching some rare breeds of dragons. I've only found vague references to something the dragons refer to as 'the outsiders'. Unfortunately the texts aren't any more specific then that, and I haven't been able to translate much of the text I've found. One particular [note] has me very puzzled.");
		}
		else {
			quest::say("I'm utterly fascinated by all things draconic. There are many tomes in the temple's libraries that catalog much of their species' history. Some day I'll have to travel to the frozen land of Velious and see what other secrets I can learn there.");
		}
	}
	elsif ($text=~/^note$/i || $text=~/what note/i) {
		if (defined $qglobals{bard15} && $qglobals{bard15} >= 4 && plugin::check_hasitem($client, 77613)) {
			quest::say("I was paging through one of the tomes in the temple library when a scrap of paper fell from between the pages. So far I've been unable to translate it, but I can tell it's not nearly as old as the tome it fell from. Someone must have left it there while they were studying dragons as well. It's very odd though, it looks as if it's a piece of a bigger text that was torn apart. Perhaps if I find the other pieces of the note it will become clearer. Take a look if you like, perhaps you can make something of it. If you're able to translate it I would be eternally grateful.");
			quest::summonitem(77632 + int(rand(7)));
		}
	}
	elsif ($text=~/lambent armor/i) {
		quest::say("Lambent armor is custom-crafted armor, made especially for bards. It is forged by the MeadowGreen brothers and then enchanted by the followers of Solusek Ro. If you are interested, I can tell you about [lambent gauntlets], [lambent greaves] and [lambent boots]. Cryssia can tell you about other lambent armor.");
	}
	elsif ($text=~/lambent stone/i) {
		quest::say("'Lambent stones are gemstones of great power. They are midnight blue in color - if you want more information on them you should ask Genni.");
	}
	elsif ($text=~/boots/i) {
		quest::say("'Lambent boots are the boots of choice for most bards. If you can bring me firewalker boots from a Solusek Mage and the middle portion of the rune of the One Eye from Froon then I will give you a pair of lambent boots. Oh, I almost forgot! I will need a lambent sapphire as well.");
	}
	elsif ($text=~/gauntlets/i) {
		quest::say("Lambent gauntlets are exceptionally well made gauntlets. If you are interested, I will give you a pair, but you will have to bring me the following items that I need for a trade with the followers of Solusek Ro. I need shin gauntlets from a froglok knight and black silk gloves from Castle Mistmoore. You will also need to talk to Genni about getting me a lambent star ruby. Bring me these items and you will earn lambent gauntlets.");
	}
	elsif ($text=~/greaves/i) {
		quest::say("There are no finer leggings for a bard than lambent greaves. Collect for me two pairs of lesser greaves and I will give you some. Bring me icy greaves from the caverns of Permafrost and shin greaves from a ghoul knight, as well as a lambent fire opal and I will bestow a pair of lambent greaves upon you.");
	}
}

sub EVENT_ITEM {
    # Bard Epic 1.5: handing in any prism while holding all eight returns the prism and starts the Kithicor crest search
    if (defined $qglobals{bard15} && $qglobals{bard15} == 4) {
        my $is_prism = 0;
        for my $p (77618 .. 77625) { $is_prism = 1 if $itemcount{$p}; }
        if ($is_prism) {
            my $has_all = 1;
            for my $p (77618 .. 77625) {
                $has_all = 0 unless $itemcount{$p} || plugin::check_hasitem($client, $p);
            }
            plugin::return_items(\%itemcount);
            if ($has_all) {
                quest::say("Thank Veeshan you're here! I discovered how to create the draconic prism! The secret has been here all along. One of the ancient crests of the temple was the key! It seems we are not the first bards to undertake the quest for the draconic prism. I'll explain later, but you must hurry, the crest has been stolen! Not a day ago it was here, so the thief can't have gotten far. You must find the thief and recover the crest $name!");
                quest::setglobal("bard15", 5, 5, "F");
            }
            return;
        }
    }
    # Match a 2318 - Firewalker Boots, a 10119 - Lambent Sapphire, and a 10561 - Rune of the One Eye
    if (plugin::check_handin(\%itemcount, 2318 => 1, 10119 => 1, 10561 => 1)) {
        quest::say("'Quality boots for a quality bard. Well done, $name.");
        quest::summonitem(4159); # Lambent Boots
        quest::ding();
        quest::faction(415, 10); # + Temple of Solusek Ro
        quest::faction(416, -1); # - Shadowed Men
        quest::exp(1000);
    }
    # Match a 2319 - Black Silk Gloves, a 10117 - Lambent Star Ruby, and a 4114 - Shin Gauntlets
    elsif (plugin::check_handin(\%itemcount, 2319 => 1, 10117 => 1, 4114 => 1)) {
        quest::say("Well done, $name, you have justly earned your pair of lambent gauntlets.");
        quest::summonitem(4157); # Lambent Gauntlets
        quest::ding();
        quest::faction(415, 10); # + Temple of Solusek Ro
        quest::faction(416, -1); # - Shadowed Men
        quest::exp(1000);
    }
    # Match a 4115 - Icy Greaves, a 10128 - Lambent Fire Opal, and a 4116 - Shin Greaves
    elsif (plugin::check_handin(\%itemcount, 4115 => 1, 10128 => 1, 4116 => 1)) {
        quest::say("I always knew that you would earn these lambent greaves, $name, you just had that look about you. Well done!");
        quest::summonitem(4158); # Lambent Greaves
        quest::ding();
        quest::faction(415, 10); # + Temple of Solusek Ro
        quest::faction(416, -1); # - Shadowed Men
        quest::exp(1000);
    }

    plugin::return_items(\%itemcount);
}

