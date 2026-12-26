# Collect Braxi (Braxi Encapsulator Device, item 64062) - Braxi Roundup (task 612010)
sub EVENT_SPELL_EFFECT_NPC {
	my $client = $entity_list->GetClientByID($caster_id);
	return unless $client;
	return unless $client->GetZoneID() == 728;
	return unless quest::istaskactive(612010);
	return unless quest::istaskactivityactive(612010, 2);
	my $npc_id = $npc->GetNPCTypeID();
	return unless $npc_id == 728064;
	$client->UpdateTaskActivity(612010, 2, 1);
	$client->Message(15, "The Braxi Encapsulator Device folds the skiddish braxi into a flash of light.");
	$npc->Depop();
}
