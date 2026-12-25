#include "../bot.h"
#include "../client.h"

extern ZoneDatabase database;

void command_zone(Client *c, const Seperator *sep)
{
	int arguments = sep->argnum;
	if (!arguments) {
		c->Message(Chat::White, "Usage: #zone [Zone ID|Zone Short Name] [X] [Y] [Z]");
		return;
	}

	// input: (first arg)
	// zone identifier can be a string of a zone name or its ID
	std::string zone_input = sep->arg[1];
	uint32      zone_id    = 0;

	// if input is id
	if (Strings::IsNumber(zone_input)) {
		zone_id = Strings::ToInt(zone_input);

		// validate
		if (zone_id != 0 && !GetZone(zone_id)) {
			c->Message(Chat::White, fmt::format("Could not find zone by id [{}]", zone_id).c_str());
			return;
		}
	}
	else {
		// validate
		if (!ZoneStore::Instance()->GetZone(zone_input)) {
			c->Message(Chat::White, fmt::format("Could not find zone by short_name [{}]", zone_input).c_str());
			return;
		}

		// validate we got id
		zone_id = ZoneID(zone_input);
		if (zone_id == 0) {
			c->Message(Chat::White, fmt::format("Could not find zone id by short_name [{}]", zone_input).c_str());
			return;
		}
	}

	// if zone identifier is a number and the id is 0, send to safe coordinates of the local zone
	if (Strings::IsNumber(zone_input) && zone_id == 0) {
		c->Message(Chat::White, "Sending you to the safe coordinates of this zone.");

		c->MovePC(
			0.0f,
			0.0f,
			0.0f,
			0.0f,
			0,
			ZoneToSafeCoords
		);
		return;
	}

	// This block is necessary to clean up any bot objects owned by a Client
	if (RuleB(Bots, Enabled) && zone_id != c->GetZoneID()) {
		Bot::ProcessClientZoneChange(c);
	}

	// fetch zone data
	auto zd = GetZoneVersionWithFallback(zone_id, 0);
	if (zone_id == 0) {
		c->Message(Chat::White, fmt::format("Failed to find zone with fallback [{}]", zone_id).c_str());
		return;
	}

	// coordinates
	auto x         = sep->IsNumber(2) ? Strings::ToFloat(sep->arg[2]) : (zd ? zd->safe_x : 0.0f);
	auto y         = sep->IsNumber(3) ? Strings::ToFloat(sep->arg[3]) : (zd ? zd->safe_y : 0.0f);
	auto z         = sep->IsNumber(4) ? Strings::ToFloat(sep->arg[4]) : (zd ? zd->safe_z : 0.0f);

	// Housing neighborhoods live in one permanent instance. A plain #zone to the
	// neighborhood short name would otherwise drop the caller into the empty base
	// instance 0 (no catalog, marker, plot search or house data). Route it to the
	// housing neighborhood instance instead, the same path as OP_RealEstateGo.
	if (RuleB(Housing, EnablePlayerHousing) && zone_id != 0) {
		auto hood = database.QueryDatabase(fmt::format(
			"SELECT h.instance_id FROM housing_neighborhoods h JOIN instance_list i ON i.id=h.instance_id "
			"WHERE h.zone_id={} AND h.zone_version=0 AND i.zone=h.zone_id AND i.version=h.zone_version LIMIT 1", zone_id));
		if (hood.Success() && hood.RowCount() == 1 && hood.begin()[0]) {
			auto instance = Strings::ToUnsignedInt(hood.begin()[0]);
			if (instance && instance <= 32000) {
				if (!database.CheckInstanceByCharID(instance, c->CharacterID()) && !database.AddClientToInstance(instance, c->CharacterID())) {
					c->Message(Chat::Red, "Could not enter the housing neighborhood instance.");
					return;
				}
				c->MovePC(zone_id, instance, x, y, z, zd ? zd->safe_heading : 0.0f);
				return;
			}
		}
	}

	// Always solicit the zone change. ZoneToSafeCoords is the evac/succor
	// idiom: the client answers with a zero zone id and the server then
	// resolves the destination to the player's *current* zone, so `#zone
	// <other>` bounces back. Landing at the destination's safe point is
	// preserved by passing its safe coordinates explicitly.
	c->MovePC(
		zone_id,
		x,
		y,
		z,
		zd ? zd->safe_heading : 0.0f,
		0,
		ZoneSolicited
	);
}
