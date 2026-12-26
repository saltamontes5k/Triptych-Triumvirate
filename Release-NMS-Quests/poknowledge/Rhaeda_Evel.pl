# Rhaeda Evel - Plane of Knowledge, werewolf by the tree near the main bank.
# 2010 mission "Under Your Skin" (task 620016): root out the true Skinwalker
# hiding near the Greater Faydark safe point.  (Live ran this in the
# Snarlstone Dens; eastkorlacha is dz-instanced only on this server, so the
# encounter lives in a remote gfaydark pocket instead.)
# Seasonal (peq_halloween); spawn is flag-gated.
sub EVENT_SAY {
	if (!quest::is_content_flag_enabled('peq_halloween')) {
		quest::say("*A low growl* ... return during the Nights of the Dead.");
		return;
	}
	if ($text=~/hail/i) {
		if (!quest::istaskactive(620016)) {
			quest::say("It wears skin that is not its own and hides among three of itself. [Willing] to pull it out by the root?");
		} else {
			quest::say("[Where] did I say it was hiding?");
		}
	}
	elsif ($text=~/willing/i && !quest::istaskactive(620016)) {
		quest::say("Then listen. In Greater Faydark, on the open ground just south of the safe point, the Skinwalker waits with two of its fakes. Hail it, and watch which one bleeds true. Kill a fake and two more spring up - so find the real one.");
		quest::assigntask(620016);
	}
	elsif ($text=~/where/i && quest::istaskactive(620016)) {
		quest::say("Greater Faydark, just south of the safe point. Look for the open ground at the edge of the trees - it hides in plain sight there, thinking itself clever.");
	}
}
