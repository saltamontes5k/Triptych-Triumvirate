#pragma once
#include "MQ2Main.h"
#include <vector>
#include <string>

// One row of vault state as sent by the server's VAULTDATA|ADD protocol line
// (17 pipe-separated fields: VAULTDATA|ADD|page|slot|item_id|charges|icon|name|
//  bag_contents|aug1..aug6|nodrop|bagslots). The client add-on owns this side of
// the wire, so the struct mirrors the server format rather than any native layout.
struct VaultItemData {
	int page;
	int slot;
	uint32_t item_id;
	int charges;
	uint32_t icon;
	std::string name;
	std::string bag_contents;
	uint32_t aug[6];
	bool nodrop;
	int bag_slots;

	VaultItemData()
		: page(0), slot(0), item_id(0), charges(0), icon(0),
		  nodrop(false), bag_slots(0)
	{
		aug[0] = aug[1] = aug[2] = aug[3] = aug[4] = aug[5] = 0;
	}
};

// One row of a hoard-style tab (the vault window's Craft Hoard and Tome tabs), as sent
// by the server's CRAFTDATA|ADD / TOMESDATA|ADD lines. Same 15-field shape as the vault
// row; the charges field carries the merged stack's qty and the bag/aug fields are
// always empty.
struct HoardItemData {
	int page;
	int slot;
	uint32_t item_id;
	int qty;
	uint32_t icon;
	std::string name;
	bool nodrop;

	HoardItemData()
		: page(0), slot(0), item_id(0), qty(0), icon(0), nodrop(false)
	{
	}
};

// Which tab the single shared list is showing; the view decides how a row's data slot
// and the Deposit/Withdraw buttons are interpreted.
enum class VaultView { Vault, Craft, Tome };

class VaultWnd : public CCustomWnd {
public:
	VaultWnd();
	~VaultWnd();

	int WndNotification(CXWnd* pWnd, unsigned int Message, void* data);

	static void Initialize();
	static void Shutdown();
	// Feed every incoming chat line through here; only bare "VAULTDATA|" protocol
	// lines are consumed, human chat (including the [NMS] prefixed text) is ignored.
	static void OnIncomingChat(const char* line);
	// Same contract for the Craft Hoard's CRAFTDATA| lines (routed by MQ2ChatHook)...
	static void OnCraftChat(const char* line);
	// ...and for the Tome tab's TOMESDATA| lines.
	static void OnTomeChat(const char* line);
	static void OnSetGameState(int state);
	static VaultWnd* GetInstance();

	void PopulateList();

private:
	static VaultWnd* s_instance;

	CListWnd* m_pVaultList;
	CButtonWnd* m_pDepositButton;
	CButtonWnd* m_pWithdrawButton;
	CButtonWnd* m_pBankButton;
	CButtonWnd* m_pMerchantButton;
	CButtonWnd* m_pPageButtons[10];
	// Craft Hoard and Tome tabs + the craft page arrows. Any of these may be null on a
	// skin whose NMS_VaultWnd.xml predates those tabs; that view stays unavailable then.
	// A whole-hoard server ignores the arrows' page number (they refresh the list there).
	CButtonWnd* m_pCraftButton;
	CButtonWnd* m_pTomeButton;
	CButtonWnd* m_pPrevButton;
	CButtonWnd* m_pNextButton;
	CXWnd* m_pDescriptionLabel;

	int m_open_page;
	std::vector<VaultItemData> m_items;

	// Hoard-style view state (Craft / Tome). The server sends each whole hoard as one
	// scrolling list; the page field is kept only because the wire still carries it
	// (always 1 now).
	VaultView m_view;
	int m_craft_page;
	int m_tome_page;
	std::vector<HoardItemData> m_craft_items;
	std::vector<HoardItemData> m_tome_items;

	const VaultItemData* FindSlot(int slot) const;
	const HoardItemData* FindHoardItem(const std::vector<HoardItemData>& items, uint32_t item_id) const;
	void PopulateHoardList(const std::vector<HoardItemData>& items, const char* empty_text);
	void UpdateDescription();
	static void SendServerCommand(const char* format, ...);
};
