# Slots (Perl arcade game). Three reels, one payline, a server-wide jackpot
# funded by 2% of every bet and shared by every slots machine on the shard.
# Odds are set close to a real corner-machine strip: ~84% return before the
# jackpot money is counted back. Loaded by plugin::arcade_load("slots").

package plugin;

use strict;
use warnings;

my @SLOT_SYMBOLS = (
	# glyph, colour, weight (weight becomes strip copies)
	[ "7",    0xFFFFD24A, 1 ],
	[ "\x{2605}", 0xFFBFD4FF, 3 ],   # star
	[ "\x{25C6}", 0xFF5FD0E0, 4 ],   # diamond
	[ "\x{2665}", 0xFFE05050, 5 ],   # heart
	[ "BAR",  0xFFD8A040, 6 ],
	[ "O",    0xFFE8C060, 7 ],        # coin
);

my @SLOT_STRIP;      # 26-entry reel: every stop position is one strip cell
my $SLOT_STRIP_LEN;
my @SLOT_CHIPS = (1, 5, 25, 100, 500);
my $SLOT_JACKPOT_KEY = "arcade_slots_jackpot_cp";   # server-wide, copper
my $SLOT_JACKPOT_SEED = 100000;                      # 100 plat

sub _slot_strip {
	unless (@SLOT_STRIP) {
		for my $sym (@SLOT_SYMBOLS) {
			push @SLOT_STRIP, ($sym->[0]) x $sym->[2];
		}
		# deterministic shuffle so the reel does not read as blocks
		my $seed = 12345;
		for my $i (reverse 1 .. $#SLOT_STRIP) {
			$seed = ($seed * 1103515245 + 12345) & 0x7FFFFFFF;
			my $j = $seed % ($i + 1);
			@SLOT_STRIP[ $i, $j ] = @SLOT_STRIP[ $j, $i ];
		}
		$SLOT_STRIP_LEN = scalar @SLOT_STRIP;
	}
	return \@SLOT_STRIP;
}

sub _slot_glyph_color {
	my ($g) = @_;
	for my $sym (@SLOT_SYMBOLS) {
		return ($sym->[0], $sym->[1]) if $sym->[0] eq $g;
	}
	return ($g, 0xFFFFFFFF);
}

sub _slot_jackpot_cp {
	my $v = quest::get_data($SLOT_JACKPOT_KEY);
	return $SLOT_JACKPOT_SEED if !defined $v || $v eq "";
	return int($v);
}

sub _slot_jackpot_set {
	my ($cp) = @_;
	$cp = $SLOT_JACKPOT_SEED if $cp < $SLOT_JACKPOT_SEED;
	quest::set_data($SLOT_JACKPOT_KEY, int($cp));
}

sub arcade_game_slots {
	return {
		key    => "slots",
		title  => "Arcade Slots",
		width  => 560,
		height => 420,
		style  => "night",

		start => sub {
			my ($g) = @_;
			plugin::_slot_strip();
			$g->{bet}    = 0;
			$g->{busy}   = 0;
			$g->{tick}   = 0;
			$g->{msg}    = "Click chips to bet, then Spin.";
			$g->{pos}    = [ 0, 7, 13 ];
			$g->{stop}   = [ 0, 0, 0 ];
			$g->{middle} = [ $SLOT_STRIP[0], $SLOT_STRIP[7], $SLOT_STRIP[13] ];
			$g->refresh();
		},

		draw => sub {
			my ($g, $canvas) = @_;
			my $strip = plugin::_slot_strip();
			my $len   = $SLOT_STRIP_LEN;

			# jackpot banner
			my $jp_plat = int(plugin::_slot_jackpot_cp() / 1000);
			$canvas->text(280, 8, "JACKPOT  " . plugin::arcade_commas($jp_plat) . " platinum",
				{ size => 14, align => 1, color => "gold" });

			# reel housing
			$canvas->panel(20, 34, 324, 200, { fill => 0xFF10141E, border_px => 2 });
			for my $r (0 .. 2) {
				my $x = 26 + $r * 106;
				$canvas->panel($x, 40, 100, 188, { fill => 0xFF1B2230, border_px => 1 });
				for my $row (0 .. 2) {
					my $p   = ($g->{pos}[$r] + $row - 1) % $len;
					$p += $len if $p < 0;
					my $sym = $strip->[$p];
					my ($glyph, $col) = plugin::_slot_glyph_color($sym);
					my $cy = 40 + 32 + $row * 62;
					if ($glyph eq "BAR") {
						$canvas->text($x + 50, $cy, "BAR", { size => 20, align => 1, color => $col });
					}
					else {
						$canvas->text($x + 50, $cy, $glyph, { size => 34, align => 1, color => $col });
					}
				}
			}
			# the single payline: middle row
			$canvas->line(22, 134, 342, 134, "gold", 2);

			# bet + chips
			$canvas->text(182, 246, "Bet " . plugin::arcade_commas($g->{bet}),
				{ size => 12, align => 1, color => "white" });

			my $cx = 40;
			for my $v (@SLOT_CHIPS) {
				my $sel = ($g->{bet} >= $v && !$g->{busy});
				$canvas->ring($cx, 292, 15, $sel ? "gold" : ($v >= 100 ? "gold" : ($v >= 25 ? "green" : "red")),
					$sel ? 3 : 2);
				$canvas->rect($cx - 8, 284, 16, 16, { fill => 0xFFF0EAD8, round => 8 });
				$canvas->text($cx, 284, $v, { size => 10, align => 1, color => 0xFF14120C });
				$canvas->clickable($cx - 20, 276, 40, 36, sub { my ($gg) = @_; plugin::_slot_add_chip($gg, $v); });
				$cx += 56;
			}

			# paytable
			$canvas->panel(356, 34, 192, 236, { fill => 0xFF14170F, border_px => 1 });
			$canvas->text(452, 40, "PAYS", { size => 11, align => 1, color => "gold" });
			my @rows = (
				[ "7 7 7",   "200x + POT" ],
				[ "STAR x3", "45x" ],
				[ "DIAM x3", "22x" ],
				[ "HEART x3","12x" ],
				[ "BAR x3",  "8x" ],
				[ "COIN x3", "5x" ],
				[ "two 7s",  "9x" ],
				[ "BAR/COIN", "2x" ],
				[ "two coins","1x" ],
			);
			my $ry = 60;
			for my $row (@rows) {
				$canvas->text(364, $ry, $row->[0], { size => 9, color => "white" });
				$canvas->text(540, $ry, $row->[1], { size => 9, align => 2, color => "gold" });
				$ry += 22;
			}

			$canvas->text(20, 330, $g->{msg}, { size => 11, color => ($g->{busy} ? "gray" : "white") });
		},

		buttons => [
			[ "Spin", sub { my ($g) = @_; plugin::_slot_spin($g); },
				enabled => sub { my ($g) = @_; !$g->{busy} && ($g->{bet} // 0) > 0 && $g->plat() >= $g->{bet}; },
				color => "gold" ],
			[ "Refill", sub { my ($g) = @_; plugin::_slot_refill($g); },
				enabled => sub { my ($g) = @_; !$g->{busy}; }, color => "gold" ],
			[ "Quit", sub { my ($g) = @_; my $c = $g->{you}; $c->NMSWindowClose($g->{win_id}) if $c; },
				color => "gold" ],
		],

		keys => {
			1 => sub { my ($g) = @_; plugin::_slot_add_chip($g, 1); },
			2 => sub { my ($g) = @_; plugin::_slot_add_chip($g, 5); },
			3 => sub { my ($g) = @_; plugin::_slot_add_chip($g, 25); },
			4 => sub { my ($g) = @_; plugin::_slot_add_chip($g, 100); },
			5 => sub { my ($g) = @_; plugin::_slot_add_chip($g, 500); },
			s => sub { my ($g) = @_; plugin::_slot_spin($g); },
		},
	};
}

sub _slot_add_chip {
	my ($g, $v) = @_;
	return if $g->{busy};
	my $bet = ($g->{bet} // 0) + $v;
	my $have = $g->plat();
	if ($bet > $have) {
		$bet = $have;
		$g->{msg} = "That is all the platinum you carry.";
	}
	else {
		$g->{msg} = "Bet " . plugin::arcade_commas($bet) . " -- Spin when ready.";
	}
	$g->{bet} = $bet;
}

sub _slot_refill {
	my ($g) = @_;
	return if $g->{busy};
	$g->{bet} = 25;
	$g->{msg} = "Bet reset to 25.";
}

sub _slot_spin {
	my ($g) = @_;
	return if $g->{busy};
	my $bet = $g->{bet} // 0;
	if ($bet <= 0) {
		$g->{msg} = "Click chips to set your bet first.";
		return;
	}
	if (!$g->stake($bet)) {
		$g->{msg} = "Not enough platinum for that bet.";
		return;
	}

	# 2% of the stake feeds the shared pot (kept in copper)
	plugin::_slot_jackpot_set(plugin::_slot_jackpot_cp() + $bet * 20);

	$g->{busy}   = 1;
	$g->{tick}   = 0;
	$g->{msg}    = "Spinning...";
	# reels stop left to right, a few ticks apart
	$g->{stop}   = [ map { 11 + $_ * 8 } (0, 1, 2) ];
	$g->{locked} = [ 0, 0, 0 ];

	$g->every(70, sub {
		my ($gg) = @_;
		return unless $gg->{busy};
		$gg->{tick}++;
		my $strip = plugin::_slot_strip();
		for my $r (0 .. 2) {
			next if $gg->{locked}[$r];
			$gg->{pos}[$r] = ($gg->{pos}[$r] + 1) % $SLOT_STRIP_LEN;
			if ($gg->{tick} >= $gg->{stop}[$r]) {
				$gg->{locked}[$r] = 1;
				$gg->{middle}[$r] = $strip->[ $gg->{pos}[$r] ];
			}
		}
		if ($gg->{locked}[0] && $gg->{locked}[1] && $gg->{locked}[2]) {
			plugin::_slot_finish($gg);
		}
	});
}

sub _slot_finish {
	my ($g) = @_;
	$g->{busy} = 0;
	$g->halt();

	my $strip = plugin::_slot_strip();
	my @mid = map { $strip->[ $g->{pos}[$_] ] } (0 .. 2);
	my $bet = $g->{bet} // 0;

	my $mult = 0;
	my $what = "";
	if ($mid[0] eq $mid[1] && $mid[1] eq $mid[2]) {
		my %trip = (
			"7" => 200, "\x{2605}" => 45, "\x{25C6}" => 22,
			"\x{2665}" => 12, "BAR" => 8, "O" => 5,
		);
		$mult = $trip{ $mid[0] } // 0;
		$what = $mid[0] eq "BAR" ? "three BARs" : "three " . $mid[0];
	}
	elsif (($mid[0] eq "7") + ($mid[1] eq "7") + ($mid[2] eq "7") == 2) {
		$mult = 9;
		$what = "two sevens";
	}
	elsif ($mid[0] =~ /^(BAR|O)$/ && $mid[1] =~ /^(BAR|O)$/ && $mid[2] =~ /^(BAR|O)$/) {
		$mult = 2.5;
		$what = "BAR/coin line";
	}
	elsif (($mid[0] eq "O") + ($mid[1] eq "O") + ($mid[2] eq "O") == 2) {
		$mult = 1;
		$what = "two coins";
	}

	if ($mult > 0) {
		my $won = int($bet * $mult);
		$g->payout($won);
		if ($mult == 200 && $mid[0] eq "7") {
			my $pot_plat = int(plugin::_slot_jackpot_cp() / 1000);
			$g->payout($pot_plat);
			$g->{msg} = "JACKPOT! " . plugin::arcade_commas($pot_plat) . " platinum!";
			plugin::_slot_jackpot_set($SLOT_JACKPOT_SEED);
			$g->leaderboard("slots_jackpots", $pot_plat);
		}
		else {
			$g->{msg} = ucfirst($what) . " -- +" . plugin::arcade_commas($won) . " platinum.";
		}
	}
	else {
		$g->{msg} = "No line on the payline. -" . plugin::arcade_commas($bet) . " platinum.";
	}

	$g->{bet} = 0;
	$g->refresh();
}

1;
