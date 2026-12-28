# Caerulea's Waystone (item 9921018) - group summon clicky.
# The spell itself is SE_Blank (254); the server owns the leader/combat/cooldown checks,
# the cross-zone broadcast and the normal zone-access checks on every recipient.
sub EVENT_SPELL_EFFECT_CLIENT {
	my $client = plugin::val('$client');
	return unless $client;
	$client->SummonGroupToMe();
}
