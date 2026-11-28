# Tic-Tac-Toe vs the gnome (Perl arcade game). Live-client look: tan board,
# blue X, red O, gold strike line, wins counter. Click a square; the gnome
# answers half a second later. Loaded by plugin::arcade_load("tic_tac_toe").

package plugin;

use strict;
use warnings;

my @TTT_LINES = (
	[1,2,3],[4,5,6],[7,8,9],
	[1,4,7],[2,5,8],[3,6,9],
	[1,5,9],[3,5,7],
);

my $TTT_X = 26;
my $TTT_Y = 62;
my $TTT_CELL = 100;

sub _ttt_winner {
	my ($board) = @_;
	for my $line (@TTT_LINES) {
		my $v = $board->{ $line->[0] };
		if (defined $v && defined $board->{ $line->[1] } && $v eq $board->{ $line->[1] }
			&& defined $board->{ $line->[2] } && $v eq $board->{ $line->[2] }) {
			return ($v, $line);
		}
	}
	for my $i (1 .. 9) {
		return (undef, undef) unless defined $board->{$i};
	}
	return ("draw", undef);
}

sub _ttt_cell_center {
	my ($i) = @_;
	my $col = ($i - 1) % 3;
	my $row = int(($i - 1) / 3);
	return ($TTT_X + $col * $TTT_CELL + $TTT_CELL / 2,
		$TTT_Y + $row * $TTT_CELL + $TTT_CELL / 2);
}

sub arcade_game_tic_tac_toe {
	return {
		key    => "tic_tac_toe",
		title  => "Arcade Tic-Tac-Toe",
		width  => 360,
		height => 440,
		style  => "wood",

		start => sub {
			my ($g) = @_;
			plugin::_ttt_new_board($g);
		},

		draw => sub {
			my ($g, $canvas) = @_;

			my $headline = "Your move (X)";
			$headline = "Draw!"           if ($g->{over} // "") eq "draw";
			$headline = "You win!"        if ($g->{over} // "") eq "X";
			$headline = "The gnome wins"  if ($g->{over} // "") eq "O";
			$canvas->text(180, 14, $headline, { size => 16, align => 1, color => "gold" });

			# board slab + 3x3 cells (the grid piece draws the bevels)
			$canvas->panel($TTT_X - 6, $TTT_Y - 6, $TTT_CELL * 3 + 12, $TTT_CELL * 3 + 12,
				{ fill => 0xFF6B4E2E, border_px => 2 });
			$canvas->grid($TTT_X, $TTT_Y, 3, 3, $TTT_CELL, sub {
				my ($col, $row) = @_;
				my $v = $g->{board}{ $row * 3 + $col + 1 };
				return 0xFFF0DFB8 unless defined $v;
				return 0xFFE3CBA0 if $v eq "X";
				return 0xFFE3CBA0;
			}, { action => 1 });

			for my $i (1 .. 9) {
				next unless defined $g->{board}{$i};
				my ($cx, $cy) = plugin::_ttt_cell_center($i);
				my $is_x = $g->{board}{$i} eq "X";
				$canvas->text($cx, $cy - 22, $g->{board}{$i}, {
					size => 40, align => 1,
					color => $is_x ? 0xFF2F5FD0 : 0xFFC42F2F,
				});
			}

			if ($g->{strike}) {
				my @line = @{ $g->{strike} };
				my ($x1, $y1) = plugin::_ttt_cell_center($line[0]);
				my ($x2, $y2) = plugin::_ttt_cell_center($line[2]);
				$canvas->line($x1, $y1, $x2, $y2, "gold", 5);
			}

			$canvas->text($TTT_X, 384, "Wins: " . $g->saved("wins", 0), { size => 12, color => "gold" });
			$canvas->text($TTT_X + 150, 384, "Click a square", { size => 11, color => "gray" });
		},

		on_grid => sub {
			my ($g, $cell) = @_;
			$cell += 1;
			plugin::_ttt_play($g, $cell);
		},

		buttons => [
			[ "New game", sub { my ($g) = @_; plugin::_ttt_new_board($g); }, color => "gold" ],
			[ "Quit", sub { my ($g) = @_; my $c = $g->{you}; $c->NMSWindowClose($g->{win_id}) if $c; },
				color => "gold" ],
		],

		keys => {
			n => sub { my ($g) = @_; plugin::_ttt_new_board($g); },
		},
	};
}

sub _ttt_new_board {
	my ($g) = @_;
	$g->{board}  = {};
	$g->{turn}   = "X";
	$g->{over}   = undef;
	$g->{strike} = undef;
	$g->refresh();
}

sub _ttt_play {
	my ($g, $square) = @_;
	return if $g->{over};
	return if $g->{turn} ne "X";
	return if defined $g->{board}{$square};

	$g->{board}{$square} = "X";
	plugin::_ttt_check($g);
	if (!$g->{over}) {
		$g->{turn} = "O";
		$g->after(500, sub { my ($gg) = @_; plugin::_ttt_gnome($gg); });
	}
}

sub _ttt_gnome {
	my ($g) = @_;
	return if $g->{over};

	my @open = grep { !defined $g->{board}{$_} } (1 .. 9);

	my $finds = sub {
		my ($want) = @_;
		for my $line (@TTT_LINES) {
			my ($mine, $other, $spot) = (0, 0, undef);
			for my $i (@$line) {
				my $v = $g->{board}{$i};
				if (defined $v && $v eq $want) { $mine++; }
				elsif (defined $v)             { $other++; }
				else                           { $spot = $i; }
			}
			return $spot if $mine == 2 && $other == 0 && defined $spot;
		}
		return undef;
	};

	my $move = $finds->("O") // $finds->("X");
	if (!defined $move) {
		for my $c (1, 3, 7, 9) {
			if (!defined $g->{board}{$c}) { $move = $c; last; }
		}
	}
	$move = $open[ int(rand(scalar @open)) ] if !defined $move && @open;
	return unless defined $move;

	$g->{board}{$move} = "O";
	plugin::_ttt_check($g);
	$g->{turn} = "X" if !$g->{over};
}

sub _ttt_check {
	my ($g) = @_;
	my ($who, $line) = plugin::_ttt_winner($g->{board});
	if (defined $who && $who eq "X") {
		$g->{over}   = "X";
		$g->{strike} = $line;
		$g->save("wins", $g->saved("wins", 0) + 1);
		$g->leaderboard("wins", $g->saved("wins", 0));
	}
	elsif (defined $who && $who eq "O") {
		$g->{over}   = "O";
		$g->{strike} = $line;
	}
	elsif (defined $who && $who eq "draw") {
		$g->{over} = "draw";
	}
}

1;
