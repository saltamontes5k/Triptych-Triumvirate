# Blackjack (Perl arcade game). Layout mirrors the live NMS table: bankroll,
# chip column, bet ring, dealer/player rows, TOP CHIPS board, hint line and the
# Deal/Hit/Stand/Double/Refill/Quit row. Loaded by plugin::arcade_load("blackjack").

package plugin;

use strict;
use warnings;

my @BJ_SUITS = ("h", "d", "c", "s");
my @BJ_CHIPS = (1, 5, 25, 100, 500);

sub _bj_rank_value {
	my ($rank) = @_;
	return 11 if $rank eq "A";
	return 10 if $rank eq "J" || $rank eq "Q" || $rank eq "K";
	return $rank;
}

# aces drop from 11 to 1 as needed; $hide_hole skips index 1 (the hole card)
sub _bj_hand_value {
	my ($hand, $hide_hole) = @_;
	my ($total, $aces) = (0, 0);
	my $i = 0;
	for my $card (@$hand) {
		if (!($hide_hole && $i == 1)) {
			$total += plugin::_bj_rank_value($card->{rank});
			$aces++ if $card->{rank} eq "A";
		}
		$i++;
	}
	while ($total > 21 && $aces > 0) {
		$total -= 10;
		$aces--;
	}
	return $total;
}

sub _bj_new_deck {
	my @deck;
	for my $suit (@BJ_SUITS) {
		for my $rank (2 .. 10) {
			push @deck, { rank => $rank, suit => $suit };
		}
		for my $face ("J", "Q", "K", "A") {
			push @deck, { rank => $face, suit => $suit };
		}
	}
	for my $i (reverse 1 .. $#deck) {
		my $j = int(rand($i + 1));
		@deck[ $i, $j ] = @deck[ $j, $i ];
	}
	return \@deck;
}

sub arcade_game_blackjack {
	return {
		key    => "blackjack",
		title  => "Arcade Blackjack",
		width  => 570,
		height => 420,
		style  => "felt",

		start => sub {
			my ($g) = @_;
			$g->{phase} = "bet";
			$g->{bet}   = 0;
			$g->{msg}   = "Click chips to bet, then Deal.";
			$g->{ph}    = [];
			$g->{dh}    = [];
			$g->{deck}  = undef;
			$g->refresh();
		},

		draw => sub {
			my ($g, $canvas) = @_;

			# ---- bankroll (top left, coin + platinum) ----
			$canvas->token(12, 8, "gold", 14);
			$canvas->text(32, 7, plugin::arcade_commas($g->plat()), { size => 14, color => "gold" });

			# ---- chip column: click a chip to add it to the bet ----
			my $y = 40;
			for my $v (@BJ_CHIPS) {
				my $selected = ($g->{bet} >= $v && $g->{phase} ne "player");
				my $col = $v >= 100 ? "gold" : ($v >= 25 ? "green" : "red");
				$canvas->ring(28, $y + 16, 15, $selected ? "gold" : $col, $selected ? 3 : 2);
				$canvas->rect(20, $y + 8, 16, 16, { fill => 0xFFF0EAD8, round => 8 });
				$canvas->text(28, $y + 8, $v, { size => 10, align => 1, color => 0xFF14120C });
				$canvas->clickable(8, $y, 40, 36, sub { my ($gg) = @_; plugin::_bj_add_chip($gg, $v); });
				$y += 44;
			}

			# ---- dealer row ----
			$canvas->text(104, 12, "DEALER", { size => 11, color => "gray" });
			my $i = 0;
			for my $card (@{ $g->{dh} }) {
				if ($i == 1 && ($card->{flip} // 0) < 1) {
					$canvas->card(104 + $i * 44, 28, undef, {});
				}
				else {
					$canvas->card(104 + $i * 44, 28, $card);
				}
				$i++;
			}
			if (scalar @{ $g->{dh} }) {
				# the hole card is only hidden while the hand is still being
				# played; after the dealer acts the full total must show or a
				# busted dealer reads as a made hand
				my $hide = ($g->{phase} eq "dealing" || $g->{phase} eq "player") ? 1 : 0;
				$canvas->text(320, 32, plugin::_bj_hand_value($g->{dh}, $hide), { size => 14, color => "white" });
			}

			$canvas->text(280, 92, "BLACKJACK PAYS 3 TO 2   -   DEALER STANDS ON 17",
				{ size => 10, align => 1, color => "gray" });

			# ---- bet ring ----
			my $bet = $g->{bet} // 0;
			$canvas->ring(280, 150, 22, $bet ? "gold" : "gray", $bet ? 3 : 1);
			if ($bet) {
				$canvas->chip_stack(268, 142, $bet >= 25 ? 4 : ($bet >= 5 ? 2 : 1));
			}
			$canvas->text(280, 178, "Bet " . plugin::arcade_commas($bet), { size => 12, align => 1, color => "gray" });

			# ---- player row ----
			$canvas->text(104, 224, "PLAYER (" . plugin::_bj_hand_value($g->{ph}) . ")",
				{ size => 11, color => "gray" });
			$i = 0;
			for my $card (@{ $g->{ph} }) {
				$canvas->card(104 + $i * 44, 240, $card);
				$i++;
			}

			# ---- status ----
			$canvas->text(280, 206, $g->{msg}, { size => 13, align => 1, color => "white" });

			# ---- TOP CHIPS board (below the rule line, no overlap) ----
			$canvas->panel(418, 150, 142, 116, { fill => 0xFF16311F, border_px => 1 });
			$canvas->text(489, 154, "TOP CHIPS", { size => 11, align => 1, color => "gold" });
			my $rows = $g->top("chips", 5) // [];
			my $ry = 172;
			for my $row (@$rows) {
				my $nm = $row->{name} // "?";
				$nm = substr($nm, 0, 12);
				$canvas->text(426, $ry, $nm, { size => 10, color => "white" });
				$canvas->text(552, $ry, plugin::arcade_commas($row->{value} // 0), { size => 10, align => 2, color => "gold" });
				$ry += 16;
			}
			if (!scalar @$rows) {
				$canvas->text(489, 194, "no hands yet", { size => 10, align => 1, color => "gray" });
			}

			# ---- hint ----
			$canvas->text(12, 372, "Click chips to bet, then Deal.", { size => 10, color => "gray" });
		},

		buttons => [
			[ "Deal", sub { my ($g) = @_; plugin::_bj_deal($g); },
				enabled => sub { my ($g) = @_; ($g->{phase} eq "bet" || $g->{phase} eq "done") && ($g->{bet} // 0) > 0; },
				color => "gold" ],
			[ "Hit", sub { my ($g) = @_; plugin::_bj_hit($g); },
				enabled => sub { my ($g) = @_; $g->{phase} eq "player"; }, color => "gold" ],
			[ "Stand", sub { my ($g) = @_; plugin::_bj_stand($g); },
				enabled => sub { my ($g) = @_; $g->{phase} eq "player"; }, color => "red" ],
			[ "Double", sub { my ($g) = @_; plugin::_bj_double($g); },
				enabled => sub { my ($g) = @_; $g->{phase} eq "player" && $g->plat() >= ($g->{bet} // 0); },
				color => "cyan" ],
			[ "Refill", sub { my ($g) = @_; plugin::_bj_refill($g); },
				enabled => sub { my ($g) = @_; $g->{phase} eq "bet" || $g->{phase} eq "done"; },
				color => "gold" ],
			[ "Quit", sub { my ($g) = @_; plugin::_bj_quit($g); }, color => "gold" ],
		],

		keys => {
			1 => sub { my ($g) = @_; plugin::_bj_add_chip($g, 1); },
			2 => sub { my ($g) = @_; plugin::_bj_add_chip($g, 5); },
			3 => sub { my ($g) = @_; plugin::_bj_add_chip($g, 25); },
			4 => sub { my ($g) = @_; plugin::_bj_add_chip($g, 100); },
			5 => sub { my ($g) = @_; plugin::_bj_add_chip($g, 500); },
			d => sub { my ($g) = @_; plugin::_bj_deal($g); },
			h => sub { my ($g) = @_; plugin::_bj_hit($g); },
			s => sub { my ($g) = @_; plugin::_bj_stand($g); },
			x => sub { my ($g) = @_; plugin::_bj_double($g); },
		},
	};
}

sub _bj_add_chip {
	my ($g, $v) = @_;
	# chips can be added while a hand is NOT in flight; settle() puts the game
	# back into "bet" so the next hand is one chip click + Deal away
	return if $g->{phase} eq "player" || $g->{phase} eq "dealer" || $g->{phase} eq "dealing";
	my $bet = ($g->{bet} // 0) + $v;
	my $have = $g->plat();
	if ($bet > $have) {
		$bet = $have;
		$g->{msg} = "That is all the platinum you carry.";
	}
	else {
		$g->{msg} = "Bet " . plugin::arcade_commas($bet) . " -- Deal when ready.";
	}
	$g->{bet} = $bet;
}

sub _bj_refill {
	my ($g) = @_;
	return unless $g->{phase} eq "bet" || $g->{phase} eq "done";
	$g->{bet} = 25;
	$g->{msg} = "Bet refilled to 25 -- click more chips to raise it.";
}

sub _bj_quit {
	my ($g) = @_;
	my $c = $g->{you};
	my $w = $g->{win_id};
	$c->NMSWindowClose($w) if $c && $w;
}

sub _bj_deal {
	my ($g) = @_;
	return if $g->{phase} ne "bet" && $g->{phase} ne "done";
	my $bet = $g->{bet} // 0;
	if ($bet <= 0) {
		$g->{msg} = "Click chips to set your bet first.";
		return;
	}
	if (!$g->stake($bet)) {
		$g->{msg} = "Not enough platinum for that bet.";
		return;
	}

	$g->{deck} = plugin::_bj_new_deck();
	$g->{ph}   = [];
	$g->{dh}   = [];
	$g->{phase} = "dealing";
	$g->{msg}   = "";

	push @{ $g->{ph} }, pop @{ $g->{deck} };
	push @{ $g->{dh} }, pop @{ $g->{deck} };
	push @{ $g->{ph} }, pop @{ $g->{deck} };
	push @{ $g->{dh} }, pop @{ $g->{deck} };   # hole card
	$g->{dh}[1]{flip} = 0;

	$g->after(500, sub {
		my ($gg) = @_;
		my $pv = plugin::_bj_hand_value($gg->{ph});
		my $dv = plugin::_bj_hand_value($gg->{dh}, 1);
		if ($pv == 21 || $dv == 21) {
			plugin::_bj_reveal($gg, 1);
		}
		else {
			$gg->{phase} = "player";
			$gg->{msg}   = "Hit or stand?";
		}
	});
}

sub _bj_hit {
	my ($g) = @_;
	return if $g->{phase} ne "player";
	push @{ $g->{ph} }, pop @{ $g->{deck} };
	my $v = plugin::_bj_hand_value($g->{ph});
	if ($v > 21) {
		plugin::_bj_reveal($g, 0, "bust");
	}
	elsif ($v == 21) {
		plugin::_bj_stand($g, 1);
	}
}

sub _bj_double {
	my ($g) = @_;
	return if $g->{phase} ne "player";
	my $bet = $g->{bet} // 0;
	return if $bet <= 0 || !$g->stake($bet);
	$g->{bet} = $bet * 2;
	push @{ $g->{ph} }, pop @{ $g->{deck} };
	my $v = plugin::_bj_hand_value($g->{ph});
	if ($v > 21) {
		plugin::_bj_reveal($g, 0, "bust");
	}
	else {
		plugin::_bj_stand($g, 1);
	}
}

sub _bj_stand {
	my ($g, $auto) = @_;
	return if $g->{phase} ne "player" && !$auto;
	$g->{phase} = "dealer";

	# reveal the hole card with a flip tween, then the dealer draws to 17
	$g->tween($g->{dh}[1], "flip", 1, 400, "linear", sub {
		my ($gg) = @_;
		my $draw_more;
		$draw_more = sub {
			my ($dg) = @_;
			my $v = plugin::_bj_hand_value($dg->{dh});
			if ($v < 17) {
				push @{ $dg->{dh} }, pop @{ $dg->{deck} };
				$dg->after(350, $draw_more);
			}
			else {
				plugin::_bj_settle($dg);
			}
		};
		$draw_more->($gg);
	});
}

sub _bj_reveal {
	my ($g, $natural, $how) = @_;
	$g->{phase} = "done";
	$g->tween($g->{dh}[1], "flip", 1, 400, "linear", sub {
		my ($gg) = @_;
		if ($natural) {
			my $pv = plugin::_bj_hand_value($gg->{ph});
			my $dv = plugin::_bj_hand_value($gg->{dh});
			plugin::_bj_settle($gg, ($pv == 21 && $dv == 21) ? "push" : "blackjack");
		}
		elsif (defined $how && $how eq "bust") {
			plugin::_bj_settle($gg, "bust");
		}
		else {
			plugin::_bj_settle($gg);
		}
	});
}

sub _bj_settle {
	my ($g, $how) = @_;
	$g->{phase} = "done";
	my $bet = $g->{bet} // 0;

	if (!defined $how) {
		my $pv = plugin::_bj_hand_value($g->{ph});
		my $dv = plugin::_bj_hand_value($g->{dh});
		if ($dv > 21)        { $how = "dealer_bust"; }
		elsif ($pv > $dv)    { $how = "win"; }
		elsif ($pv < $dv)    { $how = "lose"; }
		else                 { $how = "push"; }
	}

	if ($how eq "win" || $how eq "dealer_bust") {
		$g->payout($bet * 2);
		$g->{msg} = "You win +" . plugin::arcade_commas($bet) . " plat!";
	}
	elsif ($how eq "blackjack") {
		$g->payout(int($bet * 2.5));
		$g->{msg} = "Blackjack! +" . plugin::arcade_commas(int($bet * 1.5)) . " plat.";
	}
	elsif ($how eq "push") {
		$g->payout($bet);
		$g->{msg} = "Push -- bet returned.";
	}
	else {
		$g->{msg} = ($how eq "bust" ? "Bust." : "Dealer wins.") . " -" . plugin::arcade_commas($bet) . " plat.";
	}

	$g->{bet} = 0;
	$g->{phase} = "bet";          # ready for the next hand immediately
	$g->leaderboard("chips", $g->plat());
	$g->refresh();
}

1;
