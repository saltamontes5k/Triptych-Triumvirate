# NMS_market.pl -- the EQTT marketplace, drawn with the script-window engine.
#
# The stock RoF2 Marketplace window is fed by a protocol we could not recover
# (the live server's module ships its catalog over an encrypted websocket), so
# this is our own window: same idea, our data, and purchases that actually work.
#
# Opened by saying "market" (or "marketplace"/"store") to the Master of Games in
# the Bazaar. Currency is the Triune of Fate; a pack costs 5.

package plugin;

use strict;
use warnings;

my $MKT_TRIUNE   = 46779;    # Triune of Fate
my $MKT_PRICE    = 5;
my $MKT_W        = 620;
my $MKT_H        = 400;
my $MKT_ROW_H    = 34;
my $MKT_ROWS     = 7;

my @MKT_PACKS = (
	[ 9016011, "Oathbound" ],
	[ 9016021, "Forsworn" ],
	[ 9016031, "Inquisitor" ],
	[ 9016041, "Oathbreaker" ],
	[ 9016051, "Ethernauts" ],
	[ 9016061, "Against the Void" ],
	[ 9016071, "Storm Break" ],
	[ 9016081, "Travelers" ],
	[ 9016091, "Vengeful Gods" ],
	[ 9016101, "Doom of the Ancient Ones" ],
	[ 9016111, "Dragonbrood: The Anarchs" ],
	[ 9016121, "Legacies" ],
	[ 9016131, "Priestess of the Anarchs" ],
	[ 9016141, "Fall of the Estarim" ],
	[ 9016151, "Debt of the Ratonga" ],
);

my %MKT;    # window_id => { client, npc, page, sel, cat, msg }

# ---------------------------------------------------------------------------
# canvas helpers (the server parses "type,x,y,a,b,argb,aux,aux2,aux3,text")
# ---------------------------------------------------------------------------
sub _mk_piece {
	my ($client, $win, $wgt, $spec) = @_;
	$client->NMSWindowCanvasPiece($win, $wgt, $spec);
}

sub _mk_text {
	my ($c, $w, $g, $x, $y, $s, $size, $col, $align) = @_;
	plugin::_mk_piece($c, $w, $g, join(",", 6, $x, $y, 0, 0,
		plugin::_argb(plugin::arcade_color($col, 0xFFFFFFFF)), $size // 12, $align // 0, 0, "$s"));
}

sub _mk_rect {
	my ($c, $w, $g, $x, $y, $rw, $rh, $fill, $round) = @_;
	plugin::_mk_piece($c, $w, $g, join(",", 2, $x, $y, $rw, $rh,
		plugin::_argb(plugin::arcade_color($fill, 0xFF1A2233)), $round // 0, 0, 0, ""));
}

sub _mk_panel {
	my ($c, $w, $g, $x, $y, $pw, $ph, $fill, $border) = @_;
	plugin::_mk_piece($c, $w, $g, join(",", 1, $x, $y, $pw, $ph,
		plugin::_argb(plugin::arcade_color($fill, 0xFF121A2A)), 0, $border // 1, 0, ""));
}

sub _mk_line {
	my ($c, $w, $g, $x1, $y1, $x2, $y2, $col, $width) = @_;
	plugin::_mk_piece($c, $w, $g, join(",", 4, $x1, $y1, $x2, $y2,
		plugin::_argb(plugin::arcade_color($col, 0xFF3A5A9A)), $width // 1, 0, 0, ""));
}

sub _mk_icon {
	my ($c, $w, $g, $x, $y, $size, $icon_id, $fallback) = @_;
	plugin::_mk_piece($c, $w, $g, join(",", 10, $x, $y, $size, $size, 0,
		$icon_id, 0, 0, $fallback // "PACK"));
}

sub _mk_click {
	my ($c, $w, $g, $x, $y, $cw, $ch, $action) = @_;
	plugin::_mk_piece($c, $w, $g, join(",", 9, $x, $y, $cw, $ch, 0, $action, 0, 0, ""));
}

# ---------------------------------------------------------------------------
# window
# ---------------------------------------------------------------------------
sub market_open {
	my ($npc, $client) = @_;
	return unless $client;   # $npc may be undef when opened from a player script

	unless ($client->NMSWindowIsSupported()) {
		$client->Message(15, "Your client cannot draw the marketplace window.");
		return;
	}

	my $win = $client->NMSWindowOpen("market", "Marketplace", $MKT_W, $MKT_H, 1);
	unless ($win) {
		$client->Message(15, "You cannot open any more windows.");
		return;
	}
	$client->NMSWindowSetStyle($win, "0xF0141828", "0xFF3A5A9A", 0, 1);

	my $wgt = $client->NMSWindowAddCanvas($win, $MKT_W, $MKT_H - 8);
	unless (defined $wgt && $wgt >= 0) {
		$client->NMSWindowClose($win);
		return;
	}

	$MKT{$win} = {
		client => $client,
		npc    => $npc,
		canvas => $wgt,
		page   => 0,
		sel    => 0,
		cat    => 2,      # 0 all, 1 housing, 2 legends of norrath
		msg    => "",
	};
	plugin::market_draw($win);
}

sub _market_funds {
	my ($st) = @_;
	my $c = $st->{client};
	return 0 unless $c;
	return $c->CountItem($MKT_TRIUNE);
}

sub _market_visible {
	my ($st) = @_;
	# only the Legends of Norrath category has content right now
	return () if $st->{cat} != 2;
	return @MKT_PACKS;
}

sub market_draw {
	my ($win) = @_;
	my $st = $MKT{$win} or return;
	my $c = $st->{client} or return;
	return unless $c->NMSWindowIsOpen($win);

	my $g = $st->{canvas};
	$c->NMSWindowCanvasBegin($win, $g);

	# chrome
	_mk_panel($c, $win, $g, 0, 0, $MKT_W, $MKT_H, 0xFF121A2A, 2);
	_mk_text($c, $win, $g, int($MKT_W / 2), 6, "MARKETPLACE", 24, "gold", 1);
	_mk_line($c, $win, $g, 12, 38, $MKT_W - 12, 38, 0xFF3A5A9A, 2);
	_mk_text($c, $win, $g, 16, 46, "Funds: " . plugin::arcade_commas(plugin::_market_funds($st)) . " Triunes",
		12, "gold", 0);

	# categories
	_mk_panel($c, $win, $g, 12, 72, 150, 280, 0xFF0E1626, 1);
	my @cats = ("All Items", "Housing", "Legends of Norrath");
	for my $i (0 .. $#cats) {
		my $y = 82 + $i * 30;
		my $sel = ($st->{cat} == $i);
		_mk_rect($c, $win, $g, 18, $y, 138, 24, $sel ? 0xFF2A4472 : 0xFF16223A, 3);
		_mk_text($c, $win, $g, 24, $y + 5, $cats[$i], 12, $sel ? "gold" : "white", 0);
		_mk_click($c, $win, $g, 18, $y, 138, 24, 400 + $i);
	}

	# item list
	_mk_panel($c, $win, $g, 172, 72, 300, 280, 0xFF0E1626, 1);
	my @rows = plugin::_market_visible($st);
	my $pages = int((scalar(@rows) + $MKT_ROWS - 1) / $MKT_ROWS);
	$pages = 1 if $pages < 1;
	my $page = $st->{page} // 0;
	$page = 0 if $page >= $pages;
	$st->{page} = $page;

	if (!scalar @rows) {
		_mk_text($c, $win, $g, 322, 200, "No items listed in this category.", 12, "gray", 1);
	}
	else {
		for my $i (0 .. $MKT_ROWS - 1) {
			my $idx = $page * $MKT_ROWS + $i;
			last if $idx > $#rows;
			my ($item_id, $name) = @{ $rows[$idx] };
			my $y = 80 + $i * $MKT_ROW_H;
			my $sel = (($st->{sel} // 0) == $idx);
			_mk_rect($c, $win, $g, 178, $y, 288, 30, $sel ? 0xFF2A4472 : 0xFF121C2E, 3);
			_mk_icon($c, $win, $g, 182, $y + 3, 24, $item_id, "PACK");
			_mk_text($c, $win, $g, 214, $y + 8, $name . " Booster Pack", 12, "white", 0);
			_mk_text($c, $win, $g, 458, $y + 8, $MKT_PRICE . " Triunes", 12, "gold", 2);
			_mk_click($c, $win, $g, 178, $y, 288, 30, 100 + $idx);
		}
	}
	# paging
	if ($pages > 1) {
		my $py = 322;
		_mk_rect($c, $win, $g, 178, $py, 60, 22, 0xFF16223A, 3);
		_mk_text($c, $win, $g, 208, $py + 4, "Prev", 11, "white", 1);
		_mk_click($c, $win, $g, 178, $py, 60, 22, 410);
		_mk_rect($c, $win, $g, 406, $py, 60, 22, 0xFF16223A, 3);
		_mk_text($c, $win, $g, 436, $py + 4, "Next", 11, "white", 1);
		_mk_click($c, $win, $g, 406, $py, 60, 22, 411);
		_mk_text($c, $win, $g, 322, $py + 4, "Page " . ($page + 1) . "/" . $pages, 11, "gray", 1);
	}

	# preview + buy
	_mk_panel($c, $win, $g, 480, 72, 128, 280, 0xFF0E1626, 1);
	if (@rows) {
		my $idx = $st->{sel} // 0;
		$idx = 0 if $idx > $#rows;
		my ($item_id, $name) = @{ $rows[$idx] };
		_mk_icon($c, $win, $g, 512, 84, 64, $item_id, "PACK");
		_mk_text($c, $win, $g, 544, 156, $name . " Booster", 11, "white", 1);
		_mk_text($c, $win, $g, 544, 172, "Pack", 11, "white", 1);
		_mk_text($c, $win, $g, 544, 196, "Price", 11, "gray", 1);
		_mk_text($c, $win, $g, 544, 210, $MKT_PRICE . " Triunes", 12, "gold", 1);
		_mk_rect($c, $win, $g, 488, 300, 112, 26, 0xFF2A5A2A, 4);
		_mk_text($c, $win, $g, 544, 306, "Buy", 13, "white", 1);
		_mk_click($c, $win, $g, 488, 298, 112, 30, 300);
	}
	# close
	_mk_rect($c, $win, $g, 520, 360, 88, 24, 0xFF4A2020, 4);
	_mk_text($c, $win, $g, 564, 365, "Close", 12, "white", 1);
	_mk_click($c, $win, $g, 520, 358, 88, 28, 301);
	_mk_text($c, $win, $g, 16, 368, $st->{msg} // "", 11, "gold", 0);

	$c->NMSWindowSend($win);
}

sub market_on_window {
	my ($client, $e) = @_;
	return unless $client && $e;
	my $win = $e->{window_id};
	my $st = $MKT{$win} or return;

	if ($e->{kind} == 4) {    # closed by the player
		delete $MKT{$win};
		return;
	}
	return unless $e->{kind} == 6;    # canvas click

	my $action = $e->{action} // 0;
	if ($action >= 100 && $action < 400) {
		my $idx = $action - 100;
		my @rows = plugin::_market_visible($st);
		if ($idx <= $#rows) {
			$st->{sel} = $idx;
			$st->{msg} = "";
		}
	}
	elsif ($action == 300) {
		plugin::_market_buy($st, $win);
	}
	elsif ($action == 301) {
		$client->NMSWindowClose($win);
		delete $MKT{$win};
		return;
	}
	elsif ($action == 400 || $action == 401 || $action == 402) {
		$st->{cat} = $action - 400;
		$st->{page} = 0;
		$st->{sel} = 0;
	}
	elsif ($action == 410) {
		$st->{page} = ($st->{page} // 0) - 1;
		$st->{page} = 0 if $st->{page} < 0;
	}
	elsif ($action == 411) {
		$st->{page} = ($st->{page} // 0) + 1;
	}
	plugin::market_draw($win);
}

sub _market_buy {
	my ($st, $win) = @_;
	my $c = $st->{client} or return;
	my @rows = plugin::_market_visible($st);
	my $idx = $st->{sel} // 0;
	$idx = 0 if $idx > $#rows;
	my ($item_id, $name) = @{ $rows[$idx] };

	my $have = $c->CountItem($MKT_TRIUNE);
	if ($have < $MKT_PRICE) {
		$st->{msg} = "You need " . $MKT_PRICE . " Triunes of Fate to buy that pack (you have " . $have . ").";
		return;
	}

	quest::removeitem($MKT_TRIUNE, $MKT_PRICE) if $MKT_PRICE > 0;
	$c->SummonItem($item_id, 1);
	$st->{msg} = "Bought a " . $name . " Booster Pack for " . $MKT_PRICE . " Triunes.";
}

sub market_on_timer {
	# nothing periodic: the window is static until the player clicks
}

1;
