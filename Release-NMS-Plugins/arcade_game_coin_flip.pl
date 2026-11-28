# Coin Flip (Perl arcade game). Live-client look: felt table, a gold coin that
# spins on a tween, Heads/Tails plates and a real platinum stake.
# Loaded by plugin::arcade_load("coin_flip").

package plugin;

use strict;
use warnings;

my $CF_BET = 10;

sub arcade_game_coin_flip {
	return {
		key    => "coin_flip",
		title  => "Arcade Coin Flip",
		width  => 360,
		height => 300,
		style  => "felt",

		start => sub {
			my ($g) = @_;
			$g->{spin}  = 1;
			$g->{busy}  = 0;
			$g->{face}  = "?";
			$g->{msg}   = "Pick heads or tails -- " . $CF_BET . " platinum a flip.";
			$g->refresh();
		},

		draw => sub {
			my ($g, $canvas) = @_;
			my $cx = 180;
			my $cy = 118;

			# bankroll
			$canvas->token(12, 8, "gold", 14);
			$canvas->text(32, 7, plugin::arcade_commas($g->plat()), { size => 14, color => "gold" });

			# the coin: it turns edge-on while busy, then shows H or T
			my $w;
			if ($g->{busy}) {
				$w = int(88 * abs(cos(($g->{spin} // 0) * 3.14159265 * 8)));
				$w = 6 if $w < 6;
			}
			else {
				$w = 88;
			}
			my $x = $cx - int($w / 2);
			$canvas->ring($cx, $cy, 46, "gold", 3) if !$g->{busy};
			$canvas->rect($x, $cy - 44, $w, 88, { fill => 0xFFD9A233, round => 44 });
			$canvas->rect($x + 4, $cy - 40, ($w - 8 > 1 ? $w - 8 : 1), 80,
				{ fill => 0xFFF3D07A, round => 40 });
			if (!$g->{busy}) {
				my $face = $g->{face} // "?";
				my $glyph = $face eq "heads" ? "H" : ($face eq "tails" ? "T" : "?");
				$canvas->text($cx, $cy - 16, $glyph, { size => 30, align => 1, color => 0xFF6E4A08 });
			}

			$canvas->text($cx, 186, $g->{msg}, { size => 12, align => 1, color => "white" });
			$canvas->text($cx, 208, "Bet " . $CF_BET . " platinum", { size => 10, align => 1, color => "gray" });
		},

		buttons => [
			[ "Heads", sub { my ($g) = @_; plugin::_cf_flip($g, "heads"); },
				enabled => sub { my ($g) = @_; !$g->{busy} && $g->plat() >= $CF_BET; }, color => "gold" ],
			[ "Tails", sub { my ($g) = @_; plugin::_cf_flip($g, "tails"); },
				enabled => sub { my ($g) = @_; !$g->{busy} && $g->plat() >= $CF_BET; }, color => "red" ],
			[ "Quit", sub { my ($g) = @_; my $c = $g->{you}; $c->NMSWindowClose($g->{win_id}) if $c; },
				color => "gold" ],
		],

		keys => {
			h => sub { my ($g) = @_; plugin::_cf_flip($g, "heads"); },
			t => sub { my ($g) = @_; plugin::_cf_flip($g, "tails"); },
		},
	};
}

sub _cf_flip {
	my ($g, $pick) = @_;
	return if $g->{busy};
	if (!$g->stake($CF_BET)) {
		$g->{msg} = "You need " . $CF_BET . " platinum to flip.";
		return;
	}

	$g->{busy}   = 1;
	$g->{pick}   = $pick;
	$g->{face}   = "?";
	$g->{result} = (int(rand(2)) == 1) ? "heads" : "tails";
	$g->{spin}   = 0;
	$g->{msg}    = "The coin is in the air...";
	$g->tween($g, "spin", 1, 1000, "out", sub {
		my ($gg) = @_;
		$gg->{busy} = 0;
		$gg->{face} = $gg->{result};
		if ($gg->{result} eq $gg->{pick}) {
			$gg->payout($CF_BET * 2);
			$gg->{msg} = ucfirst($gg->{result}) . "! +" . $CF_BET . " platinum.";
		}
		else {
			$gg->{msg} = ucfirst($gg->{result}) . " -- you lose " . $CF_BET . " platinum.";
		}
		$gg->leaderboard("coinflip_wins", $gg->plat());
	});
}

1;
