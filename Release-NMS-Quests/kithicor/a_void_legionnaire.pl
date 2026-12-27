# a_void_legionnaire - wave mob for "Out With the Old" (kithicor).
sub EVENT_DEATH {
	# signalwith: quest::signal's second argument is a delay, so it sent signal 0 (F124, second pass)
	quest::signalwith(1500200084, 2);
}
