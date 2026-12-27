# $zoneid is set by the server for every event (the old quest::GetZoneID() call had no arguments and died at load)

sub EVENT_ZONE {
	$ssfkey = $client->AccountID() . "ssf";
	if (quest::get_data($ssfkey) == "") {
	$client->Disconnect();	
	}
}

sub EVENT_CONNECT {
	$ssfkey = $client->AccountID() . "ssf";
	if (quest::get_data($ssfkey) == "1") {
	plugin::SendToInstance("public", "cshome", 100, 0, 0, 0, "EXP", 604800);
	}
}

sub EVENT_ITEM {
	$ssfkey = $client->AccountID() . "ssf";
	if (quest::get_data($ssfkey) == "1") {
		plugin::SendToInstance("public", "cshome", 100, 0, 0, 0, "EXP", 604800);
	}

}
