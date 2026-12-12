# Crow Classic Reels -- 5x4, 1,024-way Buffalo parody for Crow's Pub & Casino.
# Loaded by plugin::arcade_load("crow_reels"). Uses the NMS arcade window engine.
package plugin;

use strict;
use warnings;

my @BETS = (20);   # single 20-plat pull: fixed 50k max + 10k pot only hold 95% at one bet
my %PAY = (
	C => [ 0, 0, 10, 50, 100, 300 ],
	M => [ 0, 0, 0, 8, 20, 80 ],
	G => [ 0, 0, 0, 6, 15, 60 ],
	E => [ 0, 0, 0, 5, 12, 50 ],
	B => [ 0, 0, 0, 4, 10, 40 ],
	A => [ 0, 0, 0, 3, 8, 25 ],
	K => [ 0, 0, 0, 2, 6, 20 ],
	Q => [ 0, 0, 0, 2, 5, 15 ],
	J => [ 0, 0, 0, 1, 4, 12 ],
	T => [ 0, 0, 0, 1, 3, 10 ],
	N => [ 0, 0, 0, 1, 2, 8 ],
);
my %MIN = ( C => 2, M => 3, G => 3, E => 3, B => 3, A => 3, K => 3, Q => 3, J => 3, T => 3, N => 3 );
my %GLYPH = (
	C => "CROW", W => "PLANAR", M => "MINO", G => "GNOLL", E => "ELEM", B => "BEET",
	A => "A", K => "K", Q => "Q", J => "J", T => "10", N => "9",
	S => "EGG", O => "COIN", F => "FEATH",
);
my %COLOR = (
	C => 0xFFFFF0C0, W => 0xFF80E0FF, M => 0xFFFF6060, G => 0xFF70E070, E => 0xFFC09060,
	B => 0xFFFFA040, A => 0xFFFFFFFF, K => 0xFFFFFFFF, Q => 0xFFFFFFFF, J => 0xFFFFFFFF,
	T => 0xFFFFFFFF, N => 0xFFFFFFFF, S => 0xFFFFD24A, O => 0xFFE8E8F0, F => 0xFFFFFFFF,
);
my %SIZE = (
	C => 13, W => 9, M => 11, G => 9, E => 11, B => 11,
	A => 24, K => 24, Q => 24, J => 24, T => 22, N => 22,
	S => 13, O => 9, F => 8,
);
my @STRIPS;
my $POT_SEED_CP = 1_000_000;     # 1,000 plat
my $POT_CAP_CP  = 10_000_000;    # 10,000 plat
my $PLAY_LIMIT  = 3_600;
my $PLAY_WINDOW = 86_400;
my $PLAY_BUCKET = 300;
my $MAX_WIN     = 50_000;
my $HOARD_SCALE = 0.63;  # coin values and tiers scaled by the RTP sweep

sub _strip_build {
	my ($reel) = @_;
	my @payload;
	if ($reel == 0 || $reel == 2) {
		push @payload, ("M") x 4, ("G") x 4, ("E") x 4, ("B") x 4;
		push @payload, ("A") x 5, ("K") x 5, ("Q") x 5, ("J") x 5, ("T") x 5, ("N") x 5;
		push @payload, "S";
	}
	elsif ($reel == 1 || $reel == 3) {
		push @payload, ("M") x 4, ("G") x 4, ("E") x 4, ("B") x 4;
		push @payload, ("A") x 4, ("K") x 4, ("Q") x 4, ("J") x 4, ("T") x 4, ("N") x 4;
		push @payload, "S";
	}
	else {
		push @payload, ("M") x 4, ("G") x 4, ("E") x 4, ("B") x 4;
		push @payload, ("A") x 5, ("K") x 5, ("Q") x 5, ("J") x 5, ("T") x 5, ("N") x 5;
		push @payload, "S";
	}

	my $seed = 2467 + $reel * 7919;
	for (my $i = $#payload; $i > 0; $i--) {
		$seed = ($seed * 1103515245 + 12345) & 0x7FFFFFFF;
		my $j = $seed % ($i + 1);
		@payload[$i, $j] = @payload[$j, $i];
	}

	my @strip = (undef) x 59;
	my @runs;
	if ($reel == 0 || $reel == 2) {
		@runs = ([0, 4, "C"], [14, 3, "C"], [28, 3, "C"], [42, 2, "C"]);
	}
	elsif ($reel == 1 || $reel == 3) {
		@runs = ([0, 4, "C"], [7, 4, "W"], [14, 3, "C"], [21, 2, "W"],
			[28, 3, "C"], [42, 2, "C"]);
	}
	else {
		@runs = ([0, 3, "C"], [7, 2, "F"], [14, 3, "C"], [21, 2, "F"], [28, 2, "C"]);
	}
	for my $run (@runs) {
		my ($start, $len, $code) = @$run;
		for my $i ($start .. $start + $len - 1) {
			$strip[$i] = $code;
		}
	}
	my $pi = 0;
	for my $i (0 .. 58) {
		next if defined $strip[$i];
		$strip[$i] = $payload[$pi++];
	}
	return \@strip;
}

sub _strips {
	unless (@STRIPS) {
		@STRIPS = map { _strip_build($_) } (0 .. 4);
	}
	return \@STRIPS;
}

sub _grid {
	my ($pos) = @_;
	my $strips = _strips();
	my @g;
	for my $r (0 .. 4) {
		my $strip = $strips->[$r];
		my $len = scalar @$strip;
		for my $row (0 .. 3) {
			$g[$r][$row] = $strip->[ ($pos->[$r] + $row) % $len ];
		}
	}
	return \@g;
}

sub _is_low_mid {
	my ($s) = @_;
	return $s =~ /^[MGEBAKQJTN]$/ ? 1 : 0;
}

sub _molt {
	my ($grid) = @_;
	my $feathers = 0;
	for my $row (0 .. 3) {
		next unless $grid->[4][$row] eq "F";
		$feathers += (rand() < 0.20) ? 2 : 1;
	}
	return (0, 0) unless $feathers;
	my $changed = 0;
	for (1 .. $feathers) {
		my $reel = int(rand(4));
		my $full = (rand() < 0.20);
		if ($full) {
			for my $row (0 .. 3) {
				if (_is_low_mid($grid->[$reel][$row])) {
					$grid->[$reel][$row] = "C";
					$changed++;
				}
			}
			next;
		}
		my $h = 2 + int(rand(3));
		my $start = int(rand(4 - $h + 1));
		for my $row ($start .. $start + $h - 1) {
			if (_is_low_mid($grid->[$reel][$row])) {
				$grid->[$reel][$row] = "C";
				$changed++;
			}
		}
	}
	return ($feathers, $changed);
}

sub _eval {
	my ($grid, $bet, $free_mult) = @_;
	my $mult = $free_mult || 1;
	my ($total, @hits) = (0);
	for my $sym (qw(C M G E B A K Q J T N)) {
		my @count;
		for my $r (0 .. 4) {
			my $n = 0;
			for my $row (0 .. 3) {
				my $s = $grid->[$r][$row];
				$n++ if $s eq $sym || $s eq "W";
			}
			push @count, $n;
		}
		my $run = 0;
		$run++ while $run < 5 && $count[$run] > 0;
		next if $run < $MIN{$sym};
		my $ways = 1;
		$ways *= $count[$_] for 0 .. $run - 1;
		my $credits = $PAY{$sym}[$run] or next;
		my $used_wild = 0;
		my @cells;
		for my $r (0 .. $run - 1) {
			for my $row (0 .. 3) {
				my $s = $grid->[$r][$row];
				if ($s eq $sym || $s eq "W") {
					push @cells, [$r, $row];
					$used_wild = 1 if $s eq "W";
				}
			}
		}
		my $m = $used_wild ? $mult : 1;
		my $win = int($credits * $ways * $bet * $m / 600);
		$win = 1 if $credits > 0 && $win < 1;   # every paying hit reads as a win
		$win = $MAX_WIN if $win > $MAX_WIN;
		$total += $win;
		push @hits, { sym => $sym, run => $run, ways => $ways, win => $win, cells => \@cells };
	}
	$total = $MAX_WIN if $total > $MAX_WIN;
	my ($top) = sort { $b->{win} <=> $a->{win} } @hits;
	return ($total, \@hits, $top);
}

sub _eggs {
	my ($grid) = @_;
	my $n = 0;
	for my $r (0 .. 4) {
		for my $row (0 .. 3) {
			$n++ if $grid->[$r][$row] eq "S";
		}
	}
	return $n;
}

sub _coins {
	my ($grid) = @_;
	my (%coins, $n);
	for my $r (0 .. 4) {
		for my $row (0 .. 3) {
			next if rand() >= 0.07;
			my @vals = (1, 1, 1, 2, 2, 3, 3, 4, 6, 10);
			$coins{"$r:$row"} = $vals[ int(rand(@vals)) ];
			$n++;
		}
	}
	return (\%coins, $n);
}

sub crow_pot_key { my ($zone) = @_; return "crow_reels_pot_$zone"; }

sub crow_pot_get {
	my ($zone) = @_;
	my $v = quest::get_data(crow_pot_key($zone));
	return $POT_SEED_CP if !defined $v || $v !~ /^\d+$/;
	$v += 0;
	$v = $POT_SEED_CP if $v < $POT_SEED_CP;
	$v = $POT_CAP_CP  if $v > $POT_CAP_CP;
	return $v;
}

sub crow_pot_add {
	my ($zone, $cp) = @_;
	return crow_pot_get($zone) if !$cp || $cp <= 0;
	my $v = crow_pot_get($zone) + int($cp);
	$v = $POT_CAP_CP if $v > $POT_CAP_CP;
	quest::set_data(crow_pot_key($zone), $v);
	return $v;
}

sub crow_pot_take {
	my ($zone) = @_;
	my $v = crow_pot_get($zone);
	quest::set_data(crow_pot_key($zone), $POT_SEED_CP);
	return $v;
}

sub crow_play_key { my ($acct) = @_; return "crow_reels_play_$acct"; }

sub crow_play_sum {
	my ($acct) = @_;
	my $raw = quest::get_data(crow_play_key($acct)) || "";
	my $now = time();
	my ($sum, @keep) = (0);
	for my $e (split /;/, $raw) {
		my ($t, $s) = split /:/, $e;
		next unless defined $t && defined $s && $t =~ /^\d+$/ && $s =~ /^\d+$/;
		next if $t < $now - $PLAY_WINDOW;
		push @keep, "$t:$s";
		$sum += $s;
	}
	quest::set_data(crow_play_key($acct), join(";", @keep));
	return $sum;
}

sub crow_play_remaining {
	my ($client) = @_;
	my $left = $PLAY_LIMIT - crow_play_sum($client->AccountID());
	return $left > 0 ? int($left / 60) : 0;
}

sub crow_death_touch {
	my ($g) = @_;
	return if $g->{dead};
	my $c = $g->{you} or return;
	return if $c->GetGM();
	$g->{dead} = 1;
	$c->NMSWindowClose($g->{win_id}) if $g->{win_id};
	$c->Message(15, "The crow's shadow falls over you. The machine kicks you for 999,999 points of damage.");
	quest::shout("[Crow's Casino] The crow collects: " . $c->GetName() . " played the reels too long.");
	# Self-damage only: this is the account's own client, never DamageArea, a group,
	# a pet, or a nearby player. The self source also zeroes the death XP loss.
	$c->Damage($c, 999_999, 0, 0, 0, 0);
}

sub crow_play_tick {
	my ($g) = @_;
	return if $g->{dead};
	return unless $g->{you} && $g->{play_last};
	my $now = time();
	my $secs = int($now - $g->{play_last});
	return if $secs <= 0;
	$g->{play_last} = $now;
	my $acct = $g->{you}->AccountID();
	my $bucket = int($now / $PLAY_BUCKET) * $PLAY_BUCKET;
	my %b;
	for my $e (split /;/, quest::get_data(crow_play_key($acct)) || "") {
		my ($t, $s) = split /:/, $e;
		next unless defined $t && defined $s && $t >= $now - $PLAY_WINDOW;
		$b{$t} += $s;
	}
	$b{$bucket} += $secs;
	quest::set_data(crow_play_key($acct), join(";", map { "$_:$b{$_}" } sort { $a <=> $b } keys %b));
	my $sum = crow_play_sum($acct);
	$g->{play_sum} = $sum;
	if ($sum >= $PLAY_LIMIT) { crow_death_touch($g); return; }
	if ($sum >= 3_300 && !$g->{warn55}) { $g->{warn55} = 1; $g->{you}->Message(15, "Five minutes."); }
	elsif ($sum >= 2_700 && !$g->{warn45}) { $g->{warn45} = 1; $g->{you}->Message(15, "Fifteen minutes."); }
}

sub _caw {
	my ($g, $ways) = @_;
	return unless $ways && $ways >= 2;
	my $text = $ways >= 50 ? "CAW!! CAW!!" : "CAW!";
	$g->{caw_until} = time() + 1.6;
	$g->{caw_text} = $text;
	return if $ways < 10;
	my $last = quest::get_data("crow_reels_caw_2") || 0;
	return if $last && time() - $last < 3;
	quest::set_data("crow_reels_caw_2", time());
	quest::shout($text);
}

sub _set_msg {
	my ($g, $msg) = @_;
	$g->{msg} = $msg;
}

sub _crow_set_bet {
	my ($g, $bet) = @_;
	return unless $g->{phase} eq "idle";
	$bet = $BETS[0];
	$g->{bet} = $bet;
	$g->save("bet", $bet);
	_set_msg($g, "Bet " . plugin::arcade_commas($bet) . " platinum.");
	$g->refresh();
}

sub _crow_spin {
	my ($g) = @_;
	return unless $g->{phase} eq "idle";
	my $bet = $g->{bet} || 20;
	if ($g->plat() < $bet) {
		_set_msg($g, "You need " . plugin::arcade_commas($bet) . " platinum.");
		$g->refresh();
		return;
	}
	if (!$g->stake($bet)) {
		_set_msg($g, "Not enough platinum.");
		$g->refresh();
		return;
	}
	my $zone = $g->{zone_id} || 2;
	my $pot = crow_pot_add($zone, int($bet * 1000 * 0.05));
	$g->{pot_cp} = $pot;

	my @pos = map { int(rand(59)) } (0 .. 4);
	my $grid = _grid(\@pos);
	$g->{pos} = \@pos;
	$g->{grid} = $grid;
	my ($feathers, $molten) = _molt($grid);
	$g->{molt} = $molten;

	my ($win, $hits, $top) = _eval($grid, $bet, 1);
	$g->{win_cells} = {};
	if ($top) {
		for my $cell (@{ $top->{cells} }) {
			$g->{win_cells}{ $cell->[0] . ":" . $cell->[1] } = 1;
		}
	}
	my $crow_ways = 0;
	for my $h (@$hits) {
		$crow_ways = $h->{ways} if $h->{sym} eq "C" && $h->{ways} > $crow_ways;
	}
	my $eggs = _eggs($grid);
	my ($coins, $coin_count) = _coins($grid);

	if ($coin_count >= 6) {
		$g->payout($win) if $win > 0;
		_hoard($g, $bet, $coins);
		$g->{msg} = "SHINY HOARD! " . $coin_count . " coins lock.";
		_caw($g, $crow_ways);
		$g->refresh();
		return;
	}

	if ($eggs >= 3) {
		$g->payout($win) if $win > 0;
		my ($spins, $mult) = $eggs >= 5 ? (25, 5) : ($eggs == 4 ? (15, 3) : (8, 2));
		$g->{free_left} += $spins;
		$g->{free_mult} = $mult if $mult > ($g->{free_mult} || 1);
		$g->{free_win} = 0;
		_g_save_free($g);
		$g->{phase} = "free";
		$g->{msg} = "GOLDEN EGG! $spins free games at x$mult.";
		_caw($g, $crow_ways);
		$g->refresh();
		$g->after(900, sub { _free_tick($g) });
		return;
	}

	if ($win > 0) {
		$g->payout($win);
		$g->{msg} = $top
			? $GLYPH{ $top->{sym} } . " " . $top->{run} . " x " . $top->{ways} . " WAYS = "
				. plugin::arcade_commas($win) . " platinum"
			: "WIN " . plugin::arcade_commas($win) . " platinum";
	}
	else {
		$g->{msg} = "No ways. -" . plugin::arcade_commas($bet) . " platinum.";
	}
	$g->{last_win} = $win;
	$g->{spins} = ($g->{spins} || 0) + 1;
	$g->save("spins", $g->{spins});
	$g->save("biggest", $win) if $win > ($g->saved("biggest", 0) || 0);
	_caw($g, $crow_ways);
	$g->{phase} = "spinning";
	$g->refresh();
	$g->after(350, sub {
		$g->{phase} = "idle" if $g->{phase} eq "spinning";
		$g->refresh();
	});
}

sub _g_save_free {
	my ($g) = @_;
	return unless $g->{you};
	$g->save("free_left", $g->{free_left} || 0);
	$g->save("free_mult", $g->{free_mult} || 1);
	$g->save("free_win",  $g->{free_win}  || 0);
}

sub _free_tick {
	my ($g) = @_;
	return unless $g->{you} && $g->{win_id} && $g->{you}->NMSWindowIsOpen($g->{win_id});
	return if $g->{dead};
	if (($g->{free_left} || 0) <= 0) {
		_g_save_free($g);
		$g->{phase} = "idle";
		$g->{msg} = "FREE GAMES COMPLETE. " . plugin::arcade_commas($g->{free_win} || 0) . " platinum.";
		$g->refresh();
		return;
	}
	$g->{free_left}--;
	my @pos = map { int(rand(59)) } (0 .. 4);
	my $grid = _grid(\@pos);
	$g->{pos} = \@pos;
	$g->{grid} = $grid;
	_molt($grid);
	my ($win, $hits, $top) = _eval($grid, $g->{bet} || 20, $g->{free_mult} || 1);
	my $crow_ways = 0;
	for my $h (@$hits) { $crow_ways = $h->{ways} if $h->{sym} eq "C" && $h->{ways} > $crow_ways; }
	$g->{win_cells} = {};
	if ($top) {
		for my $cell (@{ $top->{cells} }) {
			$g->{win_cells}{ $cell->[0] . ":" . $cell->[1] } = 1;
		}
	}
	if ($win > 0) {
		$g->payout($win);
		$g->{free_win} = ($g->{free_win} || 0) + $win;
		$g->{msg} = "FREE " . $g->{free_left} . " LEFT  +" . plugin::arcade_commas($win) . " platinum";
	}
	else {
		$g->{msg} = "FREE " . $g->{free_left} . " LEFT  no ways";
	}
	my $eggs = _eggs($grid);
	if ($eggs >= 3) {
		my ($spins, $mult) = $eggs >= 5 ? (25, 5) : ($eggs == 4 ? (15, 3) : (8, 2));
		$g->{free_left} += $spins;
		$g->{free_mult} = $mult if $mult > ($g->{free_mult} || 1);
		$g->{msg} .= "  RETRIGGER +$spins";
	}
	_g_save_free($g);
	_caw($g, $crow_ways);
	$g->refresh();
	$g->after(1000, sub { _free_tick($g) });
}

sub _hoard {
	my ($g, $bet, $coins) = @_;
	my @board;
	my $n = 0;
	for my $k (keys %$coins) {
		my ($r, $row) = split /:/, $k;
		$board[$r * 4 + $row] = int($coins->{$k} * $bet * $HOARD_SCALE);
		$n++;
	}
	my $respins = 3;
	while ($respins > 0 && $n < 20) {
		my $new = 0;
		for my $i (0 .. 19) {
			next if defined $board[$i];
			next if rand() >= 0.07;
			my @vals = (1, 1, 1, 2, 2, 3, 3, 4, 6, 10);
			$board[$i] = int($vals[ int(rand(@vals)) ] * $bet * $HOARD_SCALE);
			$new++;
			$n++;
		}
		if ($new > 0) { $respins = 3; }
		else { $respins--; }
	}
	my $pot = crow_pot_get($g->{zone_id} || 2);
	if ($pot >= $POT_CAP_CP && $n >= 12 && $n < 20) {
		for my $i (0 .. 19) {
			next if defined $board[$i];
			$board[$i] = int(2 * $bet * $HOARD_SCALE);
			$n++;
		}
	}
	my $sum = 0;
	for my $v (@board) { $sum += $v if defined $v; }
	my $tier = 0;
	my $tier_name = "";
	if ($n >= 20) { $tier = 0; $tier_name = "GRAND"; }
	elsif ($n >= 18) { $tier = int(500 * $bet * $HOARD_SCALE); $tier_name = "MAJOR"; }
	elsif ($n >= 15) { $tier = int(100 * $bet * $HOARD_SCALE); $tier_name = "MINOR"; }
	elsif ($n >= 12) { $tier = int(25 * $bet * $HOARD_SCALE); $tier_name = "MINI"; }
	my $grand = 0;
	if ($n >= 20) {
		$grand = int(crow_pot_take($g->{zone_id} || 2) / 1000);
		$tier_name = "MURDER POT";
	}
	my $total = $sum + $tier + $grand;
	$total = $MAX_WIN if $total > $MAX_WIN;
	$g->payout($total) if $total > 0;
	$g->{hoard} = \@board;
	$g->{hoard_total} = $total;
	$g->{hoard_name} = $tier_name;
	my $tier_txt = $tier_name ? " $tier_name" : "";
	$g->{hoard_msg} = "SHINY HOARD: $n coins$tier_txt +" . plugin::arcade_commas($total);
	$g->{phase} = "hoard";
	$g->{pot_cp} = crow_pot_get($g->{zone_id} || 2);
	$g->{msg} = $g->{hoard_msg};
	if ($grand > 0) {
		quest::shout("[Crow's Casino] MURDER! " . $g->{you}->GetName() . " took the Murder Pot -- "
			. plugin::arcade_commas($grand) . " platinum!");
	}
	$g->refresh();
	$g->after(1800, sub {
		$g->{phase} = "idle" if $g->{phase} eq "hoard";
		$g->refresh();
	});
}

sub arcade_game_crow_reels {
	return {
		key    => "crow_reels",
		title  => "Crow Classic Reels",
		width  => 820,
		height => 560,
		style  => "wood",
		status => 0,

		start => sub {
			my ($g) = @_;
			my $acct = $g->{you}->AccountID();
			if (crow_play_sum($acct) >= $PLAY_LIMIT) {
				crow_death_touch($g);
				return;
			}
			my $lock = "crow_reels_lock_" . $g->{you}->CharacterID();
			if (quest::get_data($lock)) {
				$g->{you}->Message(15, "A Crow Classic Reels cabinet is already open for you.");
				$g->quit();
				return;
			}
			quest::set_data($lock, "1", "600");
			$g->{zone_id}   = 2;
			$g->{pot_cp}    = crow_pot_get(2);
			$g->{pot_t}     = time();
			$g->{bet}       = $g->saved("bet", 20) || 20;
			$g->{bet}       = 20;
			$g->{phase}     = "idle";
			$g->{play_last} = time();
			$g->{play_sum}  = crow_play_sum($acct);
			$g->{free_left} = $g->saved("free_left", 0) || 0;
			$g->{free_mult} = $g->saved("free_mult", 1) || 1;
			$g->{free_win}  = $g->saved("free_win", 0) || 0;
			$g->{grid}      = _grid([ map { int(rand(59)) } (0 .. 4) ]);
			$g->{msg}       = "Click chips, then SPIN. CROW pays from two. 1,024 ways.";
			$g->every(30_000, sub { crow_play_tick($g); });
			if ($g->{free_left} > 0) {
				$g->{phase} = "free";
				$g->{msg} = "RESUME FREE GAMES: " . $g->{free_left} . " left at x" . $g->{free_mult};
				$g->after(1200, sub { _free_tick($g) });
			}
			$g->refresh();
		},

		draw => sub {
			my ($g, $canvas) = @_;
			_crow_draw($g, $canvas);
		},

		buttons => [
			[ "SPIN", sub { my ($g) = @_; _crow_spin($g); },
				enabled => sub { my ($g) = @_; $g->{phase} eq "idle" && $g->plat() >= ($g->{bet} || 20); },
				color => "gold" ],
			[ "RULES", sub { my ($g) = @_; $g->{show_rules} = !$g->{show_rules}; $g->refresh(); },
				color => "gold" ],
			[ "QUIT", sub { my ($g) = @_; $g->quit(); }, color => "gold" ],
		],

		keys => {
			space => sub { my ($g) = @_; _crow_spin($g); },
			s     => sub { my ($g) = @_; _crow_spin($g); },
			S     => sub { my ($g) = @_; _crow_spin($g); },
			r     => sub { my ($g) = @_; $g->{show_rules} = !$g->{show_rules}; $g->refresh(); },
			R     => sub { my ($g) = @_; $g->{show_rules} = !$g->{show_rules}; $g->refresh(); },
			F     => sub {
				my ($g) = @_;
				return unless $g->{you} && $g->{you}->GetGM();
				$g->{free_left} = 8; $g->{free_mult} = 2; $g->{free_win} = 0;
				$g->{phase} = "free"; $g->{msg} = "GM FREE GAMES"; $g->refresh();
				_free_tick($g);
			},
			H     => sub {
				my ($g) = @_;
				return unless $g->{you} && $g->{you}->GetGM();
				my %coins = ("0:0" => 3, "1:1" => 5, "2:2" => 2, "3:0" => 10, "4:3" => 1, "0:3" => 4);
				_hoard($g, $g->{bet} || 20, \%coins);
			},
		},

		on_close => sub {
			my ($g) = @_;
			$g->save("bet", $g->{bet});
			_g_save_free($g);
			crow_play_tick($g);
			quest::delete_data("crow_reels_lock_" . $g->{you}->CharacterID()) if $g->{you};
		},
	};
}

sub _crow_draw {
	my ($g, $c) = @_;
	my $pot = int(($g->{pot_cp} || 0) / 1000);
	$c->text(24, 10, "CROW CLASSIC REELS", { size => 20, color => "gold" });
	$c->text(796, 12, "MURDER POT  " . plugin::arcade_commas($pot) . " plat",
		{ size => 12, align => 2, color => "gold" });

	if ($g->{show_rules}) {
		_crow_rules($g, $c);
	}
	elsif (($g->{phase} || "") eq "hoard" && $g->{hoard}) {
		_crow_hoard_draw($g, $c);
	}
	else {
		_crow_grid_draw($g, $c);
	}

	# paytable
	$c->panel(488, 96, 308, 248, { fill => 0xFF14170F, border_px => 1 });
	$c->text(642, 102, "1,024 WAYS  -  NO PAYLINES", { size => 10, align => 1, color => "gold" });
	my @rows = (
		[ "CROW 2+", "10 / 50 / 100 / 300" ],
		[ "MINO 3+", "8 / 20 / 80" ],
		[ "GNOLL 3+", "6 / 15 / 60" ],
		[ "ELEM 3+", "5 / 12 / 50" ],
		[ "BEET 3+", "4 / 10 / 40" ],
		[ "A/K/Q", "3 / 2 / 2" ],
		[ "J/10/9", "1 / 1 / 1" ],
	);
	my $ry = 124;
	for my $row (@rows) {
		$c->text(500, $ry, $row->[0], { size => 9, color => "white" });
		$c->text(784, $ry, $row->[1], { size => 9, align => 2, color => "gold" });
		$ry += 22;
	}
	$c->text(500, 286, "3/4/5 EGGS = 8/15/25 FREE", { size => 8, color => "white" });
	$c->text(500, 300, "2+ FEATHERS = THE MOLT", { size => 8, color => "white" });
	$c->text(500, 314, "6+ COINS = SHINY HOARD", { size => 8, color => "white" });
	$c->text(500, 328, "20 COINS = MURDER POT", { size => 8, color => "gold" });

	# bet chips
	my $bx = 40;
	for my $v (@BETS) {
		my $sel = (($g->{bet} || 20) == $v);
		$c->ring($bx, 374, 14, $sel ? "gold" : ($v >= 250 ? "gold" : ($v >= 50 ? "green" : "red")),
			$sel ? 3 : 2);
		$c->rect($bx - 8, 366, 16, 16, { fill => 0xFFF0EAD8, round => 8 });
		$c->text($bx, 366, $v, { size => 9, align => 1, color => 0xFF14120C });
		$c->clickable($bx - 20, 358, 40, 34, sub { my ($gg) = @_; _crow_set_bet($gg, $v); });
		$bx += 56;
	}
	$c->text(410, 368, "Bet " . plugin::arcade_commas($g->{bet} || 20) . " plat",
		{ size => 11, align => 1, color => "white" });

	# responsible play bar
	my $sum = $g->{play_sum} || 0;
	my $frac = $sum / $PLAY_LIMIT;
	$frac = 1 if $frac > 1;
	$c->panel(488, 354, 308, 16, { fill => 0xFF10141E, border_px => 1 });
	$c->rect(490, 356, int(304 * $frac), 12, { fill => $frac >= 0.9 ? 0xFFC02020 : 0xFF30A050 });
	$c->text(642, 356, "RESPONSIBLE PLAY " . int($sum / 60) . "/60 MIN",
		{ size => 9, align => 1, color => "white" });

	$c->text(24, 410, $g->{msg} || "", { size => 11, color => "white" });
	$c->text(24, 432, "Session " . ($g->{spins} || 0) . " spins   Best "
		. plugin::arcade_commas($g->saved("biggest", 0) || 0) . " plat",
		{ size => 9, color => "gray" });

	if (($g->{caw_until} || 0) > time()) {
		$c->banner($g->{caw_text} || "CAW!", "gold", { size => 34, pulse => 1, y => 62 });
	}
}

sub _crow_grid_draw {
	my ($g, $c) = @_;
	my $grid = $g->{grid} || [];
	for my $r (0 .. 4) {
		for my $row (0 .. 3) {
			my $x = 24 + $r * 88;
			my $y = 96 + $row * 62;
			my $s = $grid->[$r][$row] || "";
			my $hit = $g->{win_cells}{"$r:$row"} ? 1 : 0;
			$c->panel($x, $y, 84, 58, { fill => 0xFF1A140C, border_px => $hit ? 2 : 1 });
			next unless $s;
			my $label = $GLYPH{$s} || $s;
			$c->text($x + 42, $y + 14, $label,
				{ size => ($SIZE{$s} || 12), align => 1, color => ($COLOR{$s} || 0xFFFFFFFF) });
		}
	}
}

sub _crow_hoard_draw {
	my ($g, $c) = @_;
	my $board = $g->{hoard} || [];
	for my $i (0 .. 19) {
		my $r = int($i / 4);
		my $row = $i % 4;
		my $x = 24 + $r * 88;
		my $y = 96 + $row * 62;
		$c->panel($x, $y, 84, 58, { fill => 0xFF1A140C, border_px => 1 });
		if (defined $board->[$i]) {
			$c->text($x + 42, $y + 12, "COIN", { size => 9, align => 1, color => "gold" });
			$c->text($x + 42, $y + 28, plugin::arcade_commas($board->[$i]),
				{ size => 12, align => 1, color => "white" });
		}
	}
	$c->text(244, 356, $g->{hoard_msg} || "SHINY HOARD", { size => 11, align => 1, color => "gold" });
}

sub _crow_rules {
	my ($g, $c) = @_;
	$c->panel(24, 96, 440, 248, { fill => 0xFF10141E, border_px => 1 });
	my @lines = (
		"CROW CLASSIC REELS",
		"5 reels x 4 rows, 1,024 ways. No paylines.",
		"CROW pays from two of a kind.",
		"PLANAR CROW is wild on reels 2 and 4.",
		"3/4/5 GOLDEN EGG = 8/15/25 free games.",
		"Free games: wild wins x2 / x3 / x5.",
		"2+ FEATHERS on reel 5 = THE MOLT.",
		"6+ COINS = SHINY HOARD, 3 respins, reset to 3.",
		"20 COINS = THE MURDER POT.",
		"One hour in 24 is the limit. The crow collects.",
	);
	my $y = 106;
	for my $line (@lines) {
		$c->text(36, $y, $line, { size => $y == 106 ? 14 : 10, color => $y == 106 ? "gold" : "white" });
		$y += 22;
	}
}
