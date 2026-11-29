# Snake (Perl arcade game). Arrow keys or WASD steer; the clock moves the snake.
# Best score persists per character and posts to the shared board.
# Loaded by plugin::arcade_load("snake").

package plugin;

use strict;
use warnings;

my $SNAKE_COLS = 20;
my $SNAKE_ROWS = 15;
my $SNAKE_CELL = 18;
my $SNAKE_X    = 12;
my $SNAKE_Y    = 40;

sub _snake_opposite {
	my ($a, $b) = @_;
	return ($a eq "up" && $b eq "down") || ($a eq "down" && $b eq "up")
		|| ($a eq "left" && $b eq "right") || ($a eq "right" && $b eq "left");
}

sub arcade_game_snake {
	return {
		key    => "snake",
		title  => "Arcade Snake",
		width  => $SNAKE_COLS * $SNAKE_CELL + 24,
		height => $SNAKE_ROWS * $SNAKE_CELL + 120,
		style  => "night",

		start => sub {
			my ($g) = @_;
			$g->{body}     = [ { x => 5, y => 7 }, { x => 4, y => 7 }, { x => 3, y => 7 } ];
			$g->{dir}      = "right";
			$g->{next_dir} = undef;
			$g->{alive}    = 1;
			$g->{started}  = 0;    # the clock only runs after the first direction key
			$g->{score}    = 0;
			$g->{best}     = $g->saved("best", 0);
			plugin::_snake_place_food($g);
			$g->every(150, sub { my ($gg) = @_; plugin::_snake_step($gg); });
		},

		draw => sub {
			my ($g, $canvas) = @_;

			$canvas->text($SNAKE_X, 12, "SCORE " . $g->{score}, { size => 14, color => "gold" });
			$canvas->text($SNAKE_X + 190, 12, "BEST " . $g->{best},
				{ size => 12, align => 2, color => "gray" });

			$canvas->panel($SNAKE_X - 4, $SNAKE_Y - 4, $SNAKE_COLS * $SNAKE_CELL + 8,
				$SNAKE_ROWS * $SNAKE_CELL + 8, { fill => 0xFF0E1A12, border_px => 2 });

			$canvas->grid($SNAKE_X, $SNAKE_Y, $SNAKE_COLS, $SNAKE_ROWS, $SNAKE_CELL, sub {
				my ($col, $row) = @_;
				my $i = 0;
				for my $seg (@{ $g->{body} }) {
					if ($seg->{x} == $col && $seg->{y} == $row) {
						return $i == 0 ? 0xFF8CF08C : ($i % 2 ? 0xFF3FB05A : 0xFF52CC6E);
					}
					$i++;
				}
				if ($g->{food} && $g->{food}{x} == $col && $g->{food}{y} == $row) {
					return 0xFFE03838;
				}
				return 0xFF16301F;
			}, { action => 0 });

			if (!$g->{alive}) {
				my $cx = $SNAKE_X + int($SNAKE_COLS * $SNAKE_CELL / 2);
				my $cy = $SNAKE_Y + int($SNAKE_ROWS * $SNAKE_CELL / 2);
				$canvas->panel($cx - 130, $cy - 34, 260, 60, { fill => 0xCC101010, border_px => 1 });
				$canvas->text($cx, $cy - 22, "GAME OVER", { size => 20, align => 1, color => "red" });
				$canvas->text($cx, $cy, "Score " . $g->{score} . " -- press New game",
					{ size => 11, align => 1, color => "white" });
			}
			elsif (!$g->{started}) {
				my $cx = $SNAKE_X + int($SNAKE_COLS * $SNAKE_CELL / 2);
				my $cy = $SNAKE_Y + int($SNAKE_ROWS * $SNAKE_CELL / 2);
				$canvas->panel($cx - 130, $cy - 22, 260, 44, { fill => 0xCC101010, border_px => 1 });
				$canvas->text($cx, $cy - 12, "Press an arrow key (or WASD) to start",
					{ size => 12, align => 1, color => "gold" });
			}
		},

		buttons => [
			[ "New game", sub { my ($g) = @_; plugin::_snake_new($g); },
				enabled => sub { my ($g) = @_; !$g->{alive}; }, color => "gold" ],
			[ "Quit", sub { my ($g) = @_; my $c = $g->{you}; $c->NMSWindowClose($g->{win_id}) if $c; },
				color => "gold" ],
		],

		keys => {
			up    => sub { my ($g) = @_; plugin::_snake_steer($g, "up"); },
			w     => sub { my ($g) = @_; plugin::_snake_steer($g, "up"); },
			down  => sub { my ($g) = @_; plugin::_snake_steer($g, "down"); },
			s     => sub { my ($g) = @_; plugin::_snake_steer($g, "down"); },
			left  => sub { my ($g) = @_; plugin::_snake_steer($g, "left"); },
			a     => sub { my ($g) = @_; plugin::_snake_steer($g, "left"); },
			right => sub { my ($g) = @_; plugin::_snake_steer($g, "right"); },
			d     => sub { my ($g) = @_; plugin::_snake_steer($g, "right"); },
			n     => sub { my ($g) = @_; plugin::_snake_new($g) if !$g->{alive}; },
		},
	};
}

sub _snake_steer {
	my ($g, $dir) = @_;
	return unless $g->{alive};
	$g->{started} = 1;
	$g->{next_dir} = $dir;
}

sub _snake_new {
	my ($g) = @_;
	$g->halt();
	my $start = $g->{start};
	$start->($g) if ref($start) eq 'CODE';
}

sub _snake_place_food {
	my ($g) = @_;
	for (1 .. 300) {
		my $x = int(rand($SNAKE_COLS));
		my $y = int(rand($SNAKE_ROWS));
		my $taken = 0;
		for my $seg (@{ $g->{body} }) {
			if ($seg->{x} == $x && $seg->{y} == $y) { $taken = 1; last; }
		}
		if (!$taken) {
			$g->{food} = { x => $x, y => $y };
			return;
		}
	}
	$g->{food} = { x => 0, y => 0 };
}

sub _snake_step {
	my ($g) = @_;
	return unless $g->{alive} && $g->{started};

	if (defined $g->{next_dir} && !plugin::_snake_opposite($g->{next_dir}, $g->{dir})) {
		$g->{dir} = $g->{next_dir};
	}
	$g->{next_dir} = undef;

	my $head = $g->{body}[0];
	my ($nx, $ny) = ($head->{x}, $head->{y});
	if    ($g->{dir} eq "up")    { $ny--; }
	elsif ($g->{dir} eq "down")  { $ny++; }
	elsif ($g->{dir} eq "left")  { $nx--; }
	elsif ($g->{dir} eq "right") { $nx++; }

	if ($nx < 0 || $ny < 0 || $nx >= $SNAKE_COLS || $ny >= $SNAKE_ROWS) {
		return plugin::_snake_game_over($g);
	}
	for my $i (0 .. $#{ $g->{body} } - 1) {
		if ($g->{body}[$i]{x} == $nx && $g->{body}[$i]{y} == $ny) {
			return plugin::_snake_game_over($g);
		}
	}

	unshift @{ $g->{body} }, { x => $nx, y => $ny };

	if ($g->{food} && $nx == $g->{food}{x} && $ny == $g->{food}{y}) {
		$g->{score} += 10;
		plugin::_snake_place_food($g);
	}
	else {
		pop @{ $g->{body} };
	}
}

sub _snake_game_over {
	my ($g) = @_;
	$g->{alive} = 0;
	$g->halt();
	if ($g->{score} > ($g->{best} // 0)) {
		$g->{best} = $g->{score};
		$g->save("best", $g->{best});
		$g->leaderboard("best", $g->{best});
	}
}

1;
