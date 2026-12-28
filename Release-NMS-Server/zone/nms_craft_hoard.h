#ifndef NMS_CRAFT_HOARD_H
#define NMS_CRAFT_HOARD_H

#include "../common/types.h"
#include <string>

class Client;
namespace EQ {
	class ItemInstance;
	struct ItemData;
}

// The Craft Hoard: a per-character, tradeskill-only storage tab of the Nautilus Vault
// window. One row per distinct item id - identical deposits merge into the row's qty -
// and the row keeps no per-instance state (no augs, no attunement), so it can be rebuilt
// from item_id + qty + charges alone. Capacity counts distinct stacks
// (Custom:CraftHoardCapacity); the feature gate is Custom:CraftHoard.

// Rows per Craft tab page. The tab is paged because the list control shows many fewer rows
// than the capacity ceiling; #craft_page and the window's < > arrows walk these pages.
static constexpr int NMS_CRAFT_HOARD_PAGE_SIZE = 10;

bool NmsCraftHoardEnabled();
bool NmsCraftHoardTablesReady();
// Tradeskill-worthy = the item id appears as a component in tradeskill_recipe_entries,
// or the item record itself carries the tradeskills flag.
bool NmsCraftHoardIsTradeskillItem(uint32 item_id, const EQ::ItemData *item);

// Shared gate for the loot-offer Craft action and the manual deposit: validates the
// instance (plain common item, no augs, unattuned, tradeskill-worthy) and the hoard's
// capacity. On failure *refuse (when non-null) carries a player-ready message.
bool NmsCraftHoardValidateDeposit(Client *c, const EQ::ItemInstance *inst, std::string *refuse);
// The loot-offer path: validate + write in one call. The instance is not on the cursor.
bool NmsCraftHoardTryDepositInstance(Client *c, const EQ::ItemInstance *inst, std::string *refuse);

// Opens/refreshes the Craft tab: the whole hoard is sent as one scrolling list (the int
// page parameters are legacy selectors the list no longer uses).
void NmsCraftHoardSendRefresh(Client *c, int open_page);
void NmsCraftHoardHandlePage(Client *c, int page);
void NmsCraftHoardHandleDeposit(Client *c);
void NmsCraftHoardHandleWithdraw(Client *c, uint32 item_id);
void NmsCraftHoardOnClientDestroy(Client *c);

#endif
