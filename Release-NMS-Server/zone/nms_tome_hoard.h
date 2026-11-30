#ifndef NMS_TOME_HOARD_H
#define NMS_TOME_HOARD_H

#include "../common/types.h"
#include <string>

class Client;
namespace EQ {
	class ItemInstance;
	struct ItemData;
}

// The Tome Hoard: a per-character storage tab of the Nautilus Vault window that accepts only the
// droppable tome family ("Illegible Tome of <tier> <class> Advancement", three tiers). Same shape
// as the Craft Hoard: one row per distinct item id - identical deposits merge into the row's qty -
// and the row keeps no per-instance state (no augs, no attunement), so it can be rebuilt from
// item_id + qty + charges alone. Capacity counts distinct stacks (Custom:TomeHoardCapacity); the
// feature gate is Custom:TomeHoard and the accepted tiers are Custom:TomeHoardTiers.

bool NmsTomeHoardEnabled();
bool NmsTomeHoardTablesReady();
// True when the item id belongs to the droppable tome family and its tier is accepted.
bool NmsTomeHoardIsEligibleTome(uint32 item_id, const EQ::ItemData *item);

// Shared gate for the manual deposit: validates the instance (plain common item, no augs,
// unattuned, an accepted droppable tome) and the hoard's capacity. On failure *refuse (when
// non-null) carries a player-ready message.
bool NmsTomeHoardValidateDeposit(Client *c, const EQ::ItemInstance *inst, std::string *refuse);
// Validate + write in one call. The instance is not on the cursor.
bool NmsTomeHoardTryDepositInstance(Client *c, const EQ::ItemInstance *inst, std::string *refuse);

// Opens/refreshes the Tome tab: the whole hoard is sent as one scrolling list (the int page
// parameter is a legacy selector the list no longer uses).
void NmsTomeHoardSendRefresh(Client *c, int open_page);
void NmsTomeHoardHandlePage(Client *c, int page);
void NmsTomeHoardHandleDeposit(Client *c);
void NmsTomeHoardHandleWithdraw(Client *c, uint32 item_id);

#endif
