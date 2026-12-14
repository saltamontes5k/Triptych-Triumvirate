# Crow Classic Reels -- 5x4, 1,024-way Buffalo parody for Crow pub and casino.
# Loaded by plugin::arcade_load("crow_reels"). Uses the NMS arcade window engine.
package plugin;

use strict;
use warnings;
use Time::HiRes ();

my @BETS = (20, 50, 100, 250, 500);   # 20 stays the floor; 500 is 1/200 of the 100k jackpot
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
	C => 0xFF8EA2B6, W => 0xFF80E0FF, M => 0xFFFF6060, G => 0xFF70E070, E => 0xFFC09060,
	B => 0xFFFFA040, A => 0xFFFFFFFF, K => 0xFFFFFFFF, Q => 0xFFFFFFFF, J => 0xFFFFFFFF,
	T => 0xFFFFFFFF, N => 0xFFFFFFFF, S => 0xFFFFD24A, O => 0xFFE8E8F0, F => 0xFFFFFFFF,
);
my %SIZE = (
	C => 13, W => 9, M => 11, G => 9, E => 11, B => 11,
	A => 24, K => 24, Q => 24, J => 24, T => 22, N => 22,
	S => 13, O => 9, F => 8,
);

# Scatter (EGG) count per reel. Two on the odd reels, one on the wild
# reels, lands the free-game round about once in 100 paid spins.
my @EGG_COUNT = (2, 1, 2, 1, 2);
my @STRIPS;

my $POT_SEED_CP  = 1_000_000;     # 1,000 plat
my $POT_CAP_CP   = 100_000_000;   # 100,000 plat
my $PLAY_LIMIT   = 3_600;
my $PLAY_WINDOW  = 86_400;
my $PLAY_BUCKET  = 300;
my $PLAY_FLUSH   = 25;            # persist the play clock every 25 s
my $MAX_WIN      = 100_000;

my $HOARD_SCALE  = 0.20;          # coin face value at a 20 plat bet
my $COIN_CHANCE  = 0.085;         # per empty cell, per hoard respin
my %HOARD_TIER   = (mini => 4, minor => 15, major => 45);   # x bet
my $EVAL_DIV     = 596;

my $SPIN_STEP_MS  = 42;
my $REEL_STOP_MS  = 720;
my $REEL_GAP_MS   = 190;
my $FREE_STOP_MS  = 380;
my $FREE_GAP_MS   = 110;
my $MOLT_STEP_MS  = 45;
my $MOLT_HOLD_MS  = 420;
my $HOARD_STEP_MS = 420;

sub _now { return Time::HiRes::time(); }

sub _strip_build {
	my ($reel) = @_;
	my @runs;
	if ($reel == 1 || $reel == 3) {
		@runs = ([0, 4, "C"], [7, 4, "W"], [14, 3, "C"], [21, 2, "W"],
			[28, 3, "C"], [42, 2, "C"]);
	}
	elsif ($reel == 4) {
		@runs = ([0, 3, "C"], [7, 2, "F"], [14, 3, "C"], [21, 2, "F"], [28, 2, "C"]);
	}
	else {
		@runs = ([0, 4, "C"], [14, 3, "C"], [28, 3, "C"], [42, 2, "C"]);
	}

	my $used = 0;
	$used += $_->[1] for @runs;
	my $free_cells = 59 - $used;
	my $eggs = $EGG_COUNT[$reel] || 1;

	my @payload = (("M") x 4, ("G") x 4, ("E") x 4, ("B") x 4, ("S") x $eggs);
	my @low = qw(A K Q J T N);
	my $left = $free_cells - 16 - $eggs;
	my $per = int($left / 6);
	my $extra = $left - $per * 6;
	for my $i (0 .. 5) {
		push @payload, ($low[$i]) x ($per + ($i < $extra ? 1 : 0));
	}

	my $seed = 2467 + $reel * 7919;
	for (my $i = $#payload; $i > 0; $i--) {
		$seed = ($seed * 1103515245 + 12345) & 0x7FFFFFFF;
		my $j = $seed % ($i + 1);
		@payload[$i, $j] = @payload[$j, $i];
	}

	my @strip = (undef) x 59;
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
		my $win = int($credits * $ways * $bet * $m / $EVAL_DIV);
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
	my %coins;
	my $n = 0;
	for my $r (0 .. 4) {
		for my $row (0 .. 3) {
			next if rand() >= $COIN_CHANCE;
			my @vals = (1, 1, 1, 2, 2, 3, 3, 4, 6, 10);
			$coins{"$r:$row"} = $vals[ int(rand(@vals)) ];
			$n++;
		}
	}
	return (\%coins, $n);
}

sub _egg_award {
	my ($n) = @_;
	return (20, 5) if $n >= 5;
	return (15, 3) if $n == 4;
	return (8, 2);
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
	my $now = int(_now());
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

sub _crow_play_flush {
	my ($g) = @_;
	return unless $g->{you} && ($g->{play_acc} || 0) > 0;
	my $acct = $g->{you}->AccountID();
	my $now = int(_now());
	my $bucket = int($now / $PLAY_BUCKET) * $PLAY_BUCKET;
	my %b;
	for my $e (split /;/, quest::get_data(crow_play_key($acct)) || "") {
		my ($t, $s) = split /:/, $e;
		next unless defined $t && defined $s && $t >= $now - $PLAY_WINDOW;
		$b{$t} += $s;
	}
	$b{$bucket} += $g->{play_acc};
	quest::set_data(crow_play_key($acct), join(";", map { "$_:$b{$_}" } sort { $a <=> $b } keys %b));
	$g->{play_acc} = 0;
}

sub crow_death_touch {
	my ($g) = @_;
	return if $g->{dead};
	my $c = $g->{you} or return;
	return if $c->GetGM();
	$g->{dead} = 1;
	$c->NMSWindowClose($g->{win_id}) if $g->{win_id};
	$c->Message(15, "The crow shadow falls over you. The machine kicks you for 999,999 points of damage.");
	quest::shout("[Crows Casino] The crow collects: " . $c->GetName() . " played the reels too long.");
	# Self-damage only: this is the account own client, never DamageArea, a group,
	# a pet, or a nearby player. The self source also zeroes the death XP loss.
	$c->Damage($c, 999_999, 0, 0, 0, 0);
}

sub crow_play_tick {
	my ($g, $final) = @_;
	return if $g->{dead};
	return unless $g->{you};
	my $now = _now();
	my $secs = int($now - ($g->{play_last} || $now));
	$g->{play_last} = $now;
	if ($secs <= 0) {
		_crow_play_flush($g) if $final;
		return;
	}
	$g->{play_live} = ($g->{play_live} || 0) + $secs;
	$g->{play_acc} = ($g->{play_acc} || 0) + $secs;
	_crow_play_flush($g) if $final || ($g->{play_acc} || 0) >= $PLAY_FLUSH;
	my $sum = $g->{play_live} || 0;
	if ($sum >= $PLAY_LIMIT) {
		_crow_play_flush($g);
		crow_death_touch($g);
		return;
	}
	if ($sum >= 3_300 && !$g->{warn55}) { $g->{warn55} = 1; $g->{you}->Message(15, "Five minutes."); }
	elsif ($sum >= 2_700 && !$g->{warn45}) { $g->{warn45} = 1; $g->{you}->Message(15, "Fifteen minutes."); }
}

sub _caw {
	my ($g, $ways) = @_;
	return unless $ways && $ways >= 2;
	my $text = $ways >= 50 ? "CAW!! CAW!!" : "CAW!";
	$g->{caw_until} = _now() + 1.6;
	$g->{caw_text} = $text;
	return if $ways < 10;
	my $last = quest::get_data("crow_reels_caw_2") || 0;
	return if $last && _now() - $last < 3;
	quest::set_data("crow_reels_caw_2", int(_now()));
	quest::shout($text);
}

sub _set_msg {
	my ($g, $msg) = @_;
	$g->{msg} = $msg;
}

sub _crow_set_bet {
	my ($g, $bet) = @_;
	return unless ($g->{phase} || "") eq "idle";
	return unless defined $bet;
	return unless grep { $_ == $bet } @BETS;
	$g->{bet} = $bet;
	$g->save("bet", $bet);
	_set_msg($g, "Bet " . plugin::arcade_commas($bet) . " platinum.");
}

sub _g_save_free {
	my ($g) = @_;
	return unless $g->{you};
	$g->save("free_left", $g->{free_left} || 0);
	$g->save("free_mult", $g->{free_mult} || 1);
	$g->save("free_win",  $g->{free_win}  || 0);
}

sub _crow_start_spin {
	my ($g, $free) = @_;
	my $now = _now();
	my ($stop, $gap) = $free ? ($FREE_STOP_MS, $FREE_GAP_MS) : ($REEL_STOP_MS, $REEL_GAP_MS);
	$g->{free_spin}  = $free ? 1 : 0;
	$g->{phase}      = "spin";
	$g->{spin_t0}    = $now;
	$g->{spin_base}  = [ map { int(rand(59)) } (0 .. 4) ];
	$g->{final_pos}  = [ map { int(rand(59)) } (0 .. 4) ];
	$g->{pos}        = [ @{ $g->{spin_base} } ];
	$g->{locked}     = [ (0) x 5 ];
	$g->{flash}      = [ (0) x 5 ];
	$g->{stop_t}     = [ map { ($stop + $_ * $gap) / 1000 } (0 .. 4) ];
	$g->{win_cells}  = {};
	$g->{win_show}   = undef;
	$g->{molt_cells} = undef;
	$g->{hoard_board} = undef;
	$g->{grid}       = _grid($g->{pos});
	if ($free) {
		$g->{msg} = "FREE GAMES -- " . $g->{free_left} . " left at x" . ($g->{free_mult} || 1);
	}
}

sub _crow_spin {
	my ($g) = @_;
	return unless ($g->{phase} || "") eq "idle";
	my $bet = $g->{bet} || 20;
	if ($g->plat() < $bet) {
		_set_msg($g, "You need " . plugin::arcade_commas($bet) . " platinum.");
		return;
	}
	if (!$g->stake($bet)) {
		_set_msg($g, "Not enough platinum.");
		return;
	}
	my $zone = $g->{zone_id} || 2;
	$g->{pot_cp} = crow_pot_add($zone, int($bet * 1000 * 0.05));
	$g->{msg} = "Spinning...";
	$g->{win_show} = undef;
	$g->{hoard_board} = undef;
	_crow_start_spin($g, 0);
}

sub _crow_settle {
	my ($g) = @_;
	my $now = _now();
	$g->{pos} = [ @{ $g->{final_pos} } ];
	my $grid = _grid($g->{final_pos});
	$g->{grid} = $grid;
	my @before = map { [ @{ $grid->[$_] } ] } (0 .. 4);
	my ($feathers, $molten) = _molt($grid);
	my @cells;
	for my $r (0 .. 4) {
		for my $row (0 .. 3) {
			push @cells, [ $r, $row ] if $before[$r][$row] ne $grid->[$r][$row];
		}
	}
	if (@cells) {
		$g->{grid} = \@before;
		$g->{molt_cells} = \@cells;
		$g->{molt_i} = 0;
		$g->{molt_t0} = $now;
		$g->{molt_hold} = $now + (scalar(@cells) * $MOLT_STEP_MS + $MOLT_HOLD_MS) / 1000;
		$g->{phase} = "molt";
		$g->{banner} = "THE MOLT";
		$g->{banner_t0} = $now;
		$g->{feathers} = $feathers;
		$g->{msg} = "THE MOLT -- " . scalar(@cells) . " crows land.";
		return;
	}
	$g->{grid} = $grid;
	_crow_resolve($g);
}

sub _crow_resolve {
	my ($g) = @_;
	my $now = _now();
	my $grid = $g->{grid};
	my $bet = $g->{bet} || 20;
	my $free = $g->{free_spin} ? 1 : 0;
	my $mult = $free ? ($g->{free_mult} || 1) : 1;
	my ($win, $hits, $top) = _eval($grid, $bet, $mult);
	my $eggs = _eggs($grid);
	my ($coins, $coin_count) = _coins($grid);
	$g->{win_cells} = {};
	if ($top) {
		for my $cell (@{ $top->{cells} }) {
			$g->{win_cells}{ $cell->[0] . ":" . $cell->[1] } = 1;
		}
	}
	my $crow_ways = 0;
	for my $h (@$hits) { $crow_ways = $h->{ways} if $h->{sym} eq "C" && $h->{ways} > $crow_ways; }
	if ($win > 0) {
		$g->payout($win);
		$g->{win_show} = { amount => $win, t0 => $now } if $win >= 5 * $bet;
	}
	$g->{last_win} = $win;
	_caw($g, $crow_ways);

	if ($free) {
		$g->{free_win} = ($g->{free_win} || 0) + $win;
		$g->{free_left} = ($g->{free_left} || 0) - 1;
		$g->{free_left} = 0 if $g->{free_left} < 0;
		my $msg = "FREE " . $g->{free_left} . " LEFT";
		$msg .= $win > 0 ? "  +" . plugin::arcade_commas($win) . " plat" : "  no ways";
		if ($eggs >= 3) {
			my ($spins, $nm) = _egg_award($eggs);
			$g->{free_left} += $spins;
			$g->{free_mult} = $nm if $nm > ($g->{free_mult} || 1);
			$g->{banner} = "RETRIGGER +$spins";
			$g->{banner_t0} = $now;
			$msg .= "  RETRIGGER +$spins";
		}
		$g->{msg} = $msg;
		_g_save_free($g);
		if (($g->{free_left} || 0) <= 0) {
			$g->{free_spin} = 0;
			$g->{phase} = "result";
			$g->{result_until} = $now + 2.4;
			$g->{msg} = "FREE GAMES COMPLETE.  +" . plugin::arcade_commas($g->{free_win} || 0) . " platinum.";
			$g->{banner} = "FREE GAMES COMPLETE";
			$g->{banner_t0} = $now;
		}
		else {
			$g->{phase} = "free_wait";
			$g->{wait_until} = $now + 0.55;
		}
		return;
	}

	$g->{spins} = ($g->{spins} || 0) + 1;
	$g->save("spins", $g->{spins});
	$g->save("biggest", $win) if $win > ($g->saved("biggest", 0) || 0);

	if ($coin_count >= 6) {
		_hoard($g, $bet, $coins);
		return;
	}
	if ($eggs >= 3) {
		my ($spins, $nm) = _egg_award($eggs);
		$g->{free_left} = $spins;
		$g->{free_mult} = $nm;
		$g->{free_win} = 0;
		$g->{phase} = "free_wait";
		$g->{wait_until} = $now + 1.0;
		$g->{banner} = "$spins FREE GAMES x$nm";
		$g->{banner_t0} = $now;
		_g_save_free($g);
		$g->{msg} = "GOLDEN EGG! $spins free games at x$nm.";
		return;
	}

	$g->{msg} = $win > 0 && $top
		? $GLYPH{ $top->{sym} } . " " . $top->{run} . " x " . $top->{ways} . " WAYS = "
			. plugin::arcade_commas($win) . " platinum"
		: ($win > 0 ? "WIN " . plugin::arcade_commas($win) . " platinum"
			: "No ways. -" . plugin::arcade_commas($bet) . " platinum.");
	$g->{phase} = "result";
	$g->{result_until} = $now + 1.2;
}

sub _coin_pay {
	my ($v, $bet) = @_;
	return int($v * $bet * $HOARD_SCALE);
}

sub _hoard {
	my ($g, $bet, $coins) = @_;
	my $now = _now();
	my $board = [ (undef) x 20 ];
	my $n = 0;
	for my $k (keys %$coins) {
		my ($r, $row) = split /:/, $k;
		$board->[ $r * 4 + $row ] = _coin_pay($coins->{$k}, $bet);
		$n++;
	}
	my @frames = ( [ @$board ] );
	my $respins = 3;
	my $guard = 0;
	while ($respins > 0 && $n < 20 && $guard++ < 40) {
		my $before = $n;
		for my $i (0 .. 19) {
			next if defined $board->[$i];
			next if rand() >= $COIN_CHANCE;
			my @vals = (1, 1, 1, 2, 2, 3, 3, 4, 6, 10);
			$board->[$i] = _coin_pay($vals[ int(rand(@vals)) ], $bet);
			$n++;
		}
		push @frames, [ @$board ];
		if ($n > $before) { $respins = 3; }
		else { $respins--; }
	}

	my $tier = 0;
	my $name = "";
	if ($n >= 20) { $name = "MURDER POT"; }
	elsif ($n >= 18) { $tier = int($HOARD_TIER{major} * $bet); $name = "MAJOR"; }
	elsif ($n >= 15) { $tier = int($HOARD_TIER{minor} * $bet); $name = "MINOR"; }
	elsif ($n >= 12) { $tier = int($HOARD_TIER{mini} * $bet); $name = "MINI"; }

	my $sum = 0;
	$sum += $_ for grep { defined } @$board;
	my $grand = 0;
	if ($n >= 20) { $grand = int(crow_pot_take($g->{zone_id} || 2) / 1000); }
	my $total = $sum + $tier + $grand;
	$total = $MAX_WIN if $total > $MAX_WIN;

	$g->{hoard_frames} = \@frames;
	$g->{hoard_i} = 0;
	$g->{hoard_next} = $now + 0.5;
	$g->{hoard_board} = $board;
	$g->{hoard_total} = $total;
	$g->{hoard_name} = $name;
	$g->{hoard_grand} = $grand;
	$g->{hoard_paid} = 0;
	$g->{hoard_msg} = "SHINY HOARD: $n coins" . ($name ? "  $name" : "") . "  +" . plugin::arcade_commas($total);
	$g->{phase} = "hoard";
	$g->{msg} = $g->{hoard_msg};
	$g->{pot_cp} = crow_pot_get($g->{zone_id} || 2);
	if ($grand > 0) {
		quest::shout("[Crows Casino] MURDER! " . $g->{you}->GetName() . " took the Murder Pot -- "
			. plugin::arcade_commas($grand) . " platinum!");
	}
}

sub _crow_hoard_finish {
	my ($g) = @_;
	my $now = _now();
	unless ($g->{hoard_paid}) {
		$g->payout($g->{hoard_total}) if ($g->{hoard_total} || 0) > 0;
		if (($g->{hoard_total} || 0) > 0) {
			$g->{win_show} = { amount => $g->{hoard_total}, t0 => $now };
		}
		$g->{hoard_paid} = 1;
	}
	$g->{banner} = $g->{hoard_name} ? "SHINY HOARD $g->{hoard_name}" : "SHINY HOARD";
	$g->{banner_t0} = $now;
	$g->{phase} = "result";
	$g->{result_until} = $now + 2.8;
	$g->{msg} = $g->{hoard_msg};
}

sub _crow_hoard_skip {
	my ($g) = @_;
	return unless ($g->{phase} || "") eq "hoard";
	$g->{hoard_i} = $#{ $g->{hoard_frames} || [] };
	_crow_hoard_finish($g);
}

sub _crow_flush {
	my ($g) = @_;
	my $ph = $g->{phase} || "";
	if ($ph eq "spin") {
		$g->{pos} = [ @{ $g->{final_pos} || [] } ];
		$g->{locked} = [ (1) x 5 ];
		_crow_settle($g);
	}
	if ((($g->{phase} || "") eq "molt") || (($g->{phase} || "") eq "spin")) {
		for my $c (@{ $g->{molt_cells} || [] }) { $g->{grid}[$c->[0]][$c->[1]] = "C"; }
		$g->{molt_i} = scalar @{ $g->{molt_cells} || [] };
		_crow_resolve($g) if ($g->{phase} || "") eq "molt";
	}
	if (($g->{phase} || "") eq "hoard") { _crow_hoard_finish($g); }
}

sub _crow_advance {
	my ($g) = @_;
	my $ph = $g->{phase} || "";
	my $now = _now();

	if ($ph eq "spin") {
		my $t = $now - ($g->{spin_t0} || $now);
		my $step = int($t * 1000 / $SPIN_STEP_MS);
		my $all = 1;
		for my $r (0 .. 4) {
			if ($t >= $g->{stop_t}[$r]) {
				if (!$g->{locked}[$r]) {
					$g->{locked}[$r] = 1;
					$g->{pos}[$r] = $g->{final_pos}[$r];
					$g->{flash}[$r] = $now;
				}
			}
			else {
				$all = 0;
				$g->{pos}[$r] = ($g->{spin_base}[$r] + $step) % 59;
			}
		}
		$g->{grid} = _grid($g->{pos});
		_crow_settle($g) if $all;
		return;
	}

	if ($ph eq "molt") {
		my $cells = $g->{molt_cells} || [];
		my $due = int(($now - ($g->{molt_t0} || $now)) * 1000 / $MOLT_STEP_MS) + 1;
		$due = scalar @$cells if $due > scalar @$cells;
		while (($g->{molt_i} || 0) < $due) {
			my $c = $cells->[ $g->{molt_i}++ ];
			$g->{grid}[$c->[0]][$c->[1]] = "C";
		}
		if (($g->{molt_i} || 0) >= scalar @$cells && $now >= ($g->{molt_hold} || 0)) {
			_crow_resolve($g);
		}
		return;
	}

	if ($ph eq "free_wait") {
		_crow_start_spin($g, 1) if $now >= ($g->{wait_until} || 0);
		return;
	}

	if ($ph eq "hoard") {
		if ($now >= ($g->{hoard_next} || 0)) {
			if (($g->{hoard_i} || 0) < $#{ $g->{hoard_frames} || [] }) {
				$g->{hoard_i}++;
				$g->{hoard_next} = $now + $HOARD_STEP_MS / 1000;
			}
			else {
				_crow_hoard_finish($g);
			}
		}
		return;
	}

	if ($ph eq "result") {
		$g->{phase} = "idle" if $now >= ($g->{result_until} || 0);
		return;
	}
}

sub _crow_flock {
	my ($c, $t, $n) = @_;
	$n ||= 8;
	for my $i (0 .. $n - 1) {
		my $x = int(($t * 260 + $i * 131) % 980) - 60;
		my $y = 60 + (($i * 37) % 30);
		$c->text($x, $y, "CROW", { size => 10 + ($i % 3) * 2, color => 0xFFB0A080 });
	}
}

sub _crow_draw {
	my ($g, $c) = @_;
	_crow_advance($g);
	my $now = _now();
	my $pot = int(($g->{pot_cp} || 0) / 1000);
	$c->text(24, 10, "CROW CLASSIC REELS", { size => 20, color => "gold" });
	$c->text(796, 12, "MURDER POT  " . plugin::arcade_commas($pot) . " plat",
		{ size => 12, align => 2, color => "gold" });

	my $ph = $g->{phase} || "";
	if ($g->{free_spin} && ($ph eq "free_wait" || $ph eq "spin" || $ph eq "molt")) {
		$c->text(410, 14, "FREE GAMES  " . ($g->{free_left} || 0) . "  x" . ($g->{free_mult} || 1),
			{ size => 12, align => 1, color => "white" });
	}

	my $sprite_budget = 200;
	if ($g->{show_rules}) {
		_crow_rules($g, $c);
	}
	elsif (($ph eq "hoard" || $ph eq "result") && $g->{hoard_board}) {
		_crow_hoard_draw($g, $c, \$sprite_budget);
	}
	else {
		_crow_grid_draw($g, $c, \$sprite_budget);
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
	$c->text(500, 286, "3/4/5 EGGS = 8/15/20 FREE", { size => 8, color => "white" });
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
	my $sum = $g->{play_live} || 0;
	my $frac = $sum / $PLAY_LIMIT;
	$frac = 1 if $frac > 1;
	$c->panel(488, 354, 308, 16, { fill => 0xFF10141E, border_px => 1 });
	$c->rect(490, 356, int(304 * $frac), 12, { fill => $frac >= 0.9 ? 0xFFC02020 : 0xFF30A050 });
	my $s = int($sum);
	my $mm = int($s / 60);
	my $ss = $s % 60;
	$c->text(642, 356, sprintf("RESPONSIBLE PLAY %02d:%02d / 60:00", $mm, $ss),
		{ size => 9, align => 1, color => "white" });

	$c->text(24, 410, $g->{msg} || "", { size => 11, color => "white" });
	$c->text(24, 432, "Session " . ($g->{spins} || 0) . " spins   Best "
		. plugin::arcade_commas($g->saved("biggest", 0) || 0) . " plat",
		{ size => 9, color => "gray" });

	my $big = ($g->{win_show} && $g->{win_show}{amount} >= 20 * ($g->{bet} || 20)
		&& $now - $g->{win_show}{t0} < 1.8);
	_crow_flock($c, $now, 8) if $ph eq "molt" || $big;

	my $b = "";
	if ($g->{win_show} && $now - $g->{win_show}{t0} < 1.2) {
		$b = "WIN " . plugin::arcade_commas($g->{win_show}{amount});
	}
	elsif (($g->{caw_until} || 0) > $now) {
		$b = $g->{caw_text} || "CAW!";
	}
	elsif ($g->{banner} && $now - ($g->{banner_t0} || 0) < 2.4) {
		$b = $g->{banner};
	}
	if (length $b) {
		$c->banner($b, "gold", { size => 30, pulse => 1, y => 60 });
	}
}


# ---------------------------------------------------------------------------
# pixel art -- the canvas has no sprite primitive, so each symbol is a tiny
# run-length silhouette (a run of one colour costs one rect piece). The client
# stops drawing after 290 pieces per frame, so the draw hands down a budget and
# falls back to the text glyph when it runs out.
# ---------------------------------------------------------------------------
my %SPRITE = (
	C => [ "...........", ".....#.....", "....###....", "#..#####..#", "###########", ".#########.", "...#####...", "....+..+..." ],
	S => [ "....###....", "...#####...", "..##+####..", "..#######..", "..#######..", "...#####...", "....###....", "..........." ],
	O => [ "...#####...", "..#######..", ".#########.", ".####+####.", ".#########.", "..#######..", "...#####...", "..........." ],
	F => [ ".........#.", "........##.", ".......###.", "......###..", ".....##....", "....##.....", "..###......", ".##........" ],
	W => [ ".....#.....", "....###....", "..#######..", "###########", "###########", "..#######..", "....###....", ".....#....." ],
	M => [ "##.......##", ".##.....##.", "..#######..", ".#########.", ".##.###.##.", ".#########.", "..#######..", "..........." ],
	G => [ "...........", "..##...##..", ".#########.", ".#########.", ".##.###.##.", ".#########.", "..#######..", "..........." ],
	E => [ ".....#.....", "....##.....", "...####....", "..##+###...", ".#######...", "..#####....", "...###.....", "..........." ],
	B => [ ".....#.....", "...#####...", "..#######..", ".###.###.#.", ".#########.", "..#######..", "...#####...", "..........." ],
);
my %SPAL = (
	C => { "#" => 0xFF8EA2B6, "+" => 0xFF4C5B6B },
	S => { "#" => 0xFFF0EAD8, "+" => 0xFFB8AE96 },
	O => { "#" => 0xFFFFD24A, "+" => 0xFF8A6A10 },
	F => { "#" => 0xFFF0F0F0, "+" => 0xFF909090 },
	W => { "#" => 0xFF80E0FF, "+" => 0xFF205080 },
	M => { "#" => 0xFFFF6060, "+" => 0xFF802020 },
	G => { "#" => 0xFF70E070, "+" => 0xFF205020 },
	E => { "#" => 0xFFD8A868, "+" => 0xFF704828 },
	B => { "#" => 0xFFFFA040, "+" => 0xFF804020 },
);

sub _crow_sprite_rects {
	my ($x, $y, $px, $sym) = @_;
	my $rows = $SPRITE{$sym} or return;
	my $pal = $SPAL{$sym} || {};
	my @out;
	my $w = length $rows->[0];
	for my $ry (0 .. $#$rows) {
		my $line = $rows->[$ry];
		my $rx = 0;
		while ($rx < $w) {
			my $ch = substr($line, $rx, 1);
			my $len = 1;
			$len++ while $rx + $len < $w && substr($line, $rx + $len, 1) eq $ch;
			if ($ch ne "." && $pal->{$ch}) {
				push @out, [ $x + $rx * $px, $y + $ry * $px, $len * $px, $px, $pal->{$ch} ];
			}
			$rx += $len;
		}
	}
	return \@out;
}

sub _crow_sprite {
	my ($c, $x, $y, $px, $sym, $budget) = @_;
	my $rects = _crow_sprite_rects($x, $y, $px, $sym) or return 0;
	return 0 if @$rects > $$budget;
	for my $r (@$rects) {
		$c->rect($r->[0], $r->[1], $r->[2], $r->[3], { fill => $r->[4] });
	}
	$$budget -= scalar @$rects;
	return 1;
}

sub _crow_grid_draw {
	my ($g, $c, $budget) = @_;
	my $grid = $g->{grid} || [];
	my $now = _now();
	for my $r (0 .. 4) {
		my $flash = ($g->{flash} && $g->{flash}[$r]) || 0;
		my $fresh = ($flash && $now - $flash < 0.18) ? 1 : 0;
		my $dy = $fresh ? int(7 * (1 - ($now - $flash) / 0.18)) : 0;
		for my $row (0 .. 3) {
			my $x = 24 + $r * 88;
			my $y = 96 + $row * 62 + $dy;
			my $s = $grid->[$r][$row] || "";
			my $hit = $g->{win_cells}{"$r:$row"} ? 1 : 0;
			$c->panel($x, $y, 84, 58, { fill => 0xFF1A140C, border_px => $hit ? 2 : ($fresh ? 2 : 1) });
			next unless $s;
			if ($SPRITE{$s} && _crow_sprite($c, $x + 14, $y + 9, 5, $s, $budget)) {
				next;
			}
			my $label = $GLYPH{$s} || $s;
			$c->text($x + 42, $y + 14, $label,
				{ size => ($SIZE{$s} || 12), align => 1, color => ($COLOR{$s} || 0xFFFFFFFF) });
		}
	}
}

sub _crow_hoard_draw {
	my ($g, $c, $budget) = @_;
	my $frames = $g->{hoard_frames} || [];
	my $board = $frames->[ $g->{hoard_i} || 0 ] || $g->{hoard_board} || [];
	my $now = _now();
	for my $i (0 .. 19) {
		my $r = int($i / 4);
		my $row = $i % 4;
		my $x = 24 + $r * 88;
		my $y = 96 + $row * 62;
		$c->panel($x, $y, 84, 58, { fill => 0xFF1A140C, border_px => 1 });
		if (defined $board->[$i]) {
			_crow_sprite($c, $x + 25, $y + 5, 3, "O", $budget);
			$c->text($x + 42, $y + 33, plugin::arcade_commas($board->[$i]),
				{ size => 11, align => 1, color => "white" });
		}
	}
	my $msg = $g->{hoard_msg} || "SHINY HOARD";
	$msg .= "  RESPIN " . ($g->{hoard_i} || 0) if ($g->{phase} || "") eq "hoard";
	$c->text(244, 356, $msg, { size => 11, align => 1, color => "gold" });
}

sub _crow_rules {
	my ($g, $c) = @_;
	$c->panel(24, 96, 440, 248, { fill => 0xFF10141E, border_px => 1 });
	my @lines = (
		"CROW CLASSIC REELS",
		"5 reels x 4 rows, 1,024 ways. No paylines.",
		"CROW pays from two of a kind.",
		"PLANAR CROW is wild on reels 2 and 4.",
		"3/4/5 GOLDEN EGG = 8/15/20 free games.",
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
			$g->{pot_t}     = _now();
			$g->{bet}       = $g->saved("bet", 20) || 20;
			$g->{bet}       = 20 unless grep { $_ == $g->{bet} } @BETS;
			$g->{phase}     = "idle";
			$g->{play_sum}  = crow_play_sum($acct);
			$g->{play_live} = $g->{play_sum};
			$g->{play_acc}  = 0;
			$g->{play_last} = _now();
			$g->{free_left} = $g->saved("free_left", 0) || 0;
			$g->{free_mult} = $g->saved("free_mult", 1) || 1;
			$g->{free_win}  = $g->saved("free_win", 0) || 0;
			$g->{grid}      = _grid([ map { int(rand(59)) } (0 .. 4) ]);
			$g->{msg}       = "Click chips, then SPIN. CROW pays from two. 1,024 ways.";
			$g->every(1000, sub { crow_play_tick($g); });
			if ($g->{free_left} > 0) {
				$g->{phase} = "free_wait";
				$g->{wait_until} = _now() + 1.2;
				$g->{msg} = "RESUME FREE GAMES: " . $g->{free_left} . " left at x" . $g->{free_mult};
			}
			$g->refresh();
		},

		draw => sub {
			my ($g, $canvas) = @_;
			_crow_draw($g, $canvas);
		},

		buttons => [
			[ "SPIN", sub { my ($g) = @_; _crow_spin($g); },
				enabled => sub { my ($g) = @_; ($g->{phase} || "") eq "idle" && $g->plat() >= ($g->{bet} || 20); },
				color => "gold" ],
			[ "RULES", sub { my ($g) = @_; $g->{show_rules} = !$g->{show_rules}; },
				color => "gold" ],
			[ "QUIT", sub { my ($g) = @_; $g->quit(); }, color => "gold" ],
		],

		keys => {
			space => sub {
				my ($g) = @_;
				if (($g->{phase} || "") eq "hoard") { _crow_hoard_skip($g); return; }
				_crow_spin($g);
			},
			s     => sub { my ($g) = @_; _crow_spin($g); },
			S     => sub { my ($g) = @_; _crow_spin($g); },
			r     => sub { my ($g) = @_; $g->{show_rules} = !$g->{show_rules}; },
			R     => sub { my ($g) = @_; $g->{show_rules} = !$g->{show_rules}; },
			F     => sub {
				my ($g) = @_;
				return unless $g->{you} && $g->{you}->GetGM();
				my $now = _now();
				$g->{free_left} = 8; $g->{free_mult} = 2; $g->{free_win} = 0;
				$g->{phase} = "free_wait"; $g->{wait_until} = $now;
				$g->{msg} = "GM FREE GAMES";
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
			_crow_flush($g);
			$g->save("bet", $g->{bet});
			_g_save_free($g);
			crow_play_tick($g, 1);
			quest::delete_data("crow_reels_lock_" . $g->{you}->CharacterID()) if $g->{you};
		},
	};
}

1;