#ifndef NMS_MARRIAGE_H
#define NMS_MARRIAGE_H

#include "../common/types.h"

class Client;

// Marriage state is a per-character data bucket (NMS_MarriageSpouse) holding the
// spouse's charid; see nms_marriage.cpp for why it is not a faction or a table.
namespace Marriage {
	uint32  GetSpouseCharid(uint32 charid);
	bool    IsMarried(uint32 charid);

	// Both clients must be online and in this zone. Writes both sides and
	// refreshes both consider caches; refuses if either character is married.
	bool    Marry(Client *a, Client *b);

	// Clears both sides (the spouse may be offline). Messages both when online.
	bool    Divorce(Client *c);

	// The spouse client when they are in this zone, else nullptr.
	Client *SpouseInZone(Client *c);

	// /divorce and #divorce: three consecutive invocations confirm. Returns the
	// step just reached (1..3); 3 means the caller should perform the divorce.
	uint8   AdvanceDivorcePrompt(Client *issuer, Client *target);
	void    ClearDivorcePrompt(Client *issuer);

	// The ceremony-gift ring (items.id from the wedding migration). Its click is
	// consumed by the server: it teleports the wearer to their spouse when the
	// spouse is online and the wearer may enter that zone (progression gate).
	// Returns true when the click was consumed (the item's dummy spell is
	// suppressed); false for every other item id.
	bool    TryWeddingRingClick(Client *c, uint32 item_id);
	// The progression/level gate the ring honours: GM bypass, zone min_status,
	// then the account's expansion flag for the zone (progression_atlas ->
	// progression_flags -> per-account "<account>-progress-flag-<flag>" bucket).
	bool    CanEnterZone(Client *c, uint32 zone_id);
}

// items.id of the ceremony ring; the devoted-heart clicky needs no special code
// (its daily recast is the normal item recast delay).
constexpr uint32 WEDDING_RING_ITEM_ID     = 713002;
constexpr uint32 WEDDING_RING_RECAST_S   = 300;
constexpr uint32 DEVOTED_HEART_ITEM_ID   = 713001;

#endif
