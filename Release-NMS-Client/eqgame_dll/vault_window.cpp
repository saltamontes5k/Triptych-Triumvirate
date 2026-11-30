#include "vault_window.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

extern void AddXMLFile(const char *filename);

VaultWnd* VaultWnd::s_instance = nullptr;

// VAULTDATA|CLEAR and the ADD rows that follow it arrive before (or without) a live
// window, so the in-flight burst has to be gathered outside the instance and is
// committed to it on VAULTDATA|OPEN. The Craft Hoard's CRAFTDATA| burst and the Tome's
// TOMESDATA| burst work the same way through s_craft_pending / s_tome_pending.
static std::vector<VaultItemData> s_pending;
static std::vector<HoardItemData> s_craft_pending;
static std::vector<HoardItemData> s_tome_pending;

VaultWnd* VaultWnd::GetInstance() {
	return s_instance;
}

VaultWnd::VaultWnd() : CCustomWnd("VaultWnd") {
	m_pVaultList = (CListWnd*)GetChildItem("VaultList");
	m_pDepositButton = (CButtonWnd*)GetChildItem("DepositButton");
	m_pWithdrawButton = (CButtonWnd*)GetChildItem("WithdrawButton");
	m_pBankButton = (CButtonWnd*)GetChildItem("BankButton");
	m_pMerchantButton = (CButtonWnd*)GetChildItem("MerchantButton");
	m_pCraftButton = (CButtonWnd*)GetChildItem("CraftButton");
	m_pTomeButton = (CButtonWnd*)GetChildItem("TomeButton");
	m_pPrevButton = (CButtonWnd*)GetChildItem("PrevButton");
	m_pNextButton = (CButtonWnd*)GetChildItem("NextButton");
	for (int i = 0; i < 10; ++i) {
		char name[16];
		sprintf_s(name, sizeof(name), "Page%d", i + 1);
		m_pPageButtons[i] = (CButtonWnd*)GetChildItem(name);
	}
	m_pDescriptionLabel = GetChildItem("DescriptionLabel");

	if (!m_pVaultList) WriteChatf("[Vault] Failed to find VaultList!");
	if (!m_pDepositButton) WriteChatf("[Vault] Failed to find DepositButton!");
	if (!m_pWithdrawButton) WriteChatf("[Vault] Failed to find WithdrawButton!");
	// A skin without the Craft/Tome tab pieces keeps the vault-only behavior; no warning,
	// the previous XML simply predates those tabs.
	m_view = VaultView::Vault;
	m_craft_page = 1;
	m_tome_page = 1;

	SetWndNotification(VaultWnd);

	m_open_page = 1;

	// The SIDL template carries no <Title>, so the titlebar is named here.
	CXStr title("Nautilus Vault");
	pXWnd()->SetWindowTextA(title);
}

VaultWnd::~VaultWnd() {
}

void VaultWnd::Initialize() {
	AddXMLFile("NMS_VaultWnd.xml");
}

void VaultWnd::Shutdown() {
	if (s_instance) {
		((CXWnd*)s_instance)->Show(false, false);
		delete s_instance;
		s_instance = nullptr;
	}
	s_pending.clear();
	s_craft_pending.clear();
	s_tome_pending.clear();
}

void VaultWnd::OnSetGameState(int state) {
	if (state != 5 && s_instance) {
		((CXWnd*)s_instance)->Show(false, false);
	}
}

static int SplitFields(const char* s, std::vector<std::string>& out) {
	out.clear();
	const char* p = s;
	while (true) {
		const char* bar = strchr(p, '|');
		if (bar) {
			out.push_back(std::string(p, bar - p));
			p = bar + 1;
		} else {
			out.push_back(std::string(p));
			break;
		}
	}
	return (int)out.size();
}

void VaultWnd::OnIncomingChat(const char* line) {
	if (!line || strncmp(line, "VAULTDATA|", 10) != 0) {
		return;
	}

	const char* rest = line + 10;
	if (strncmp(rest, "CLEAR", 5) == 0) {
		s_pending.clear();
		return;
	}

	if (strncmp(rest, "ADD|", 4) == 0) {
		std::vector<std::string> fields;
		if (SplitFields(rest + 4, fields) != 15) {
			return;
		}

		VaultItemData item;
		item.page = atoi(fields[0].c_str());
		item.slot = atoi(fields[1].c_str());
		item.item_id = (uint32_t)strtoul(fields[2].c_str(), NULL, 10);
		item.charges = atoi(fields[3].c_str());
		item.icon = (uint32_t)strtoul(fields[4].c_str(), NULL, 10);
		item.name = fields[5];
		item.bag_contents = fields[6];
		for (int i = 0; i < 6; ++i) {
			item.aug[i] = (uint32_t)strtoul(fields[7 + i].c_str(), NULL, 10);
		}
		item.nodrop = atoi(fields[13].c_str()) != 0;
		item.bag_slots = atoi(fields[14].c_str());
		s_pending.push_back(item);
		return;
	}

	if (strncmp(rest, "OPEN|", 5) == 0) {
		int page = atoi(rest + 5);
		if (page < 1) {
			page = 1;
		}

		if (!pSidlMgr->FindScreenPieceTemplate("VaultWnd")) {
			WriteChatf("[Vault] Template 'VaultWnd' not found! UI reload may be needed.");
			s_pending.clear();
			return;
		}

		if (!s_instance) {
			s_instance = new VaultWnd();
		}

		if (s_instance) {
			s_instance->m_items = s_pending;
			s_instance->m_open_page = page;
			s_instance->m_view = VaultView::Vault;
			// The Craft/Tome tabs retitle the window with their row/capacity count; a vault
			// page puts the window's own name back.
			CXStr title("Nautilus Vault");
			((CXWnd*)s_instance)->SetWindowTextA(title);
			s_instance->PopulateList();
			((CXWnd*)s_instance)->Show(true, true);
		}
		s_pending.clear();
		return;
	}
}

void VaultWnd::OnCraftChat(const char* line) {
	if (!line || strncmp(line, "CRAFTDATA|", 10) != 0) {
		return;
	}

	const char* rest = line + 10;
	if (strncmp(rest, "CLEAR", 5) == 0) {
		s_craft_pending.clear();
		return;
	}

	if (strncmp(rest, "ADD|", 4) == 0) {
		std::vector<std::string> fields;
		if (SplitFields(rest + 4, fields) != 15) {
			return;
		}

		HoardItemData item;
		item.page = atoi(fields[0].c_str());
		item.slot = atoi(fields[1].c_str());
		item.item_id = (uint32_t)strtoul(fields[2].c_str(), NULL, 10);
		item.qty = atoi(fields[3].c_str());
		item.icon = (uint32_t)strtoul(fields[4].c_str(), NULL, 10);
		item.name = fields[5];
		item.nodrop = atoi(fields[13].c_str()) != 0;
		s_craft_pending.push_back(item);
		return;
	}

	if (strncmp(rest, "OPEN|", 5) == 0) {
		// OPEN carries page|rows|capacity. The Craft tab is one scrolling list of the whole
		// hoard, so the page is always 1; rows/capacity only feed the title, which shows how
		// full the hoard is against Custom:CraftHoardCapacity.
		int page = 1;
		int rows = 0;
		int capacity = 0;
		sscanf_s(rest + 5, "%d|%d|%d", &page, &rows, &capacity);
		if (page < 1) {
			page = 1;
		}

		if (!pSidlMgr->FindScreenPieceTemplate("VaultWnd")) {
			WriteChatf("[Vault] Template 'VaultWnd' not found! UI reload may be needed.");
			s_craft_pending.clear();
			return;
		}

		if (!s_instance) {
			s_instance = new VaultWnd();
		}

		if (s_instance) {
			s_instance->m_craft_items = s_craft_pending;
			s_instance->m_craft_page = page;
			s_instance->m_view = VaultView::Craft;

			char title[96];
			if (capacity > 0) {
				sprintf_s(title, sizeof(title), "Nautilus Vault - Craft Hoard %d / %d", rows, capacity);
			} else {
				sprintf_s(title, sizeof(title), "Nautilus Vault - Craft Hoard");
			}
			CXStr szTitle(title);
			((CXWnd*)s_instance)->SetWindowTextA(szTitle);

			s_instance->PopulateHoardList(s_instance->m_craft_items, "< Craft Hoard is empty >");
			((CXWnd*)s_instance)->Show(true, true);
		}
		s_craft_pending.clear();
		return;
	}
}

void VaultWnd::OnTomeChat(const char* line) {
	if (!line || strncmp(line, "TOMESDATA|", 10) != 0) {
		return;
	}

	const char* rest = line + 10;
	if (strncmp(rest, "CLEAR", 5) == 0) {
		s_tome_pending.clear();
		return;
	}

	if (strncmp(rest, "ADD|", 4) == 0) {
		std::vector<std::string> fields;
		if (SplitFields(rest + 4, fields) != 15) {
			return;
		}

		HoardItemData item;
		item.page = atoi(fields[0].c_str());
		item.slot = atoi(fields[1].c_str());
		item.item_id = (uint32_t)strtoul(fields[2].c_str(), NULL, 10);
		item.qty = atoi(fields[3].c_str());
		item.icon = (uint32_t)strtoul(fields[4].c_str(), NULL, 10);
		item.name = fields[5];
		item.nodrop = atoi(fields[13].c_str()) != 0;
		s_tome_pending.push_back(item);
		return;
	}

	if (strncmp(rest, "OPEN|", 5) == 0) {
		// OPEN carries page|rows|capacity, exactly like the Craft Hoard's burst. The Tome is
		// also one scrolling list of the whole hoard, so the page never slices it; rows and
		// capacity only feed the title.
		int page = 1;
		int rows = 0;
		int capacity = 0;
		sscanf_s(rest + 5, "%d|%d|%d", &page, &rows, &capacity);
		if (page < 1) {
			page = 1;
		}

		if (!pSidlMgr->FindScreenPieceTemplate("VaultWnd")) {
			WriteChatf("[Vault] Template 'VaultWnd' not found! UI reload may be needed.");
			s_tome_pending.clear();
			return;
		}

		if (!s_instance) {
			s_instance = new VaultWnd();
		}

		if (s_instance) {
			s_instance->m_tome_items = s_tome_pending;
			s_instance->m_tome_page = page;
			s_instance->m_view = VaultView::Tome;

			char title[96];
			if (capacity > 0) {
				sprintf_s(title, sizeof(title), "Nautilus Vault - Tome Hoard %d / %d", rows, capacity);
			} else {
				sprintf_s(title, sizeof(title), "Nautilus Vault - Tome Hoard");
			}
			CXStr szTitle(title);
			((CXWnd*)s_instance)->SetWindowTextA(szTitle);

			s_instance->PopulateHoardList(s_instance->m_tome_items, "< Tome Hoard is empty >");
			((CXWnd*)s_instance)->Show(true, true);
		}
		s_tome_pending.clear();
		return;
	}
}

static int CountBagItems(const std::string& bag_contents) {
	if (bag_contents.empty()) {
		return 0;
	}
	int count = 1;
	for (size_t i = 0; i < bag_contents.size(); ++i) {
		if (bag_contents[i] == '~') {
			++count;
		}
	}
	return count;
}

void VaultWnd::PopulateList() {
	if (!m_pVaultList) {
		return;
	}
	m_pVaultList->DeleteAll();

	int first;
	int last;
	if (m_open_page >= 1 && m_open_page <= 6) {
		first = (m_open_page - 1) * 10 + 1;
		last = first + 9;
	} else if (m_open_page == 7) {
		first = 61;
		last = 70;
	} else if (m_open_page == 8) {
		first = 71;
		last = 80;
	} else if (m_open_page == 9) {
		first = 81;
		last = 87;
	} else if (m_open_page == 10) {
		// BattleClicky page: hostile clickies that fire on engage.
		first = 88;
		last = 97;
	} else {
		first = 81;
		last = 87;
	}

	for (int slot = first; slot <= last; ++slot) {
		const VaultItemData* item = FindSlot(slot);

		char slot_text[16];
		sprintf_s(slot_text, sizeof(slot_text), "%d", slot);

		CXStr col_slot(slot_text);
		CXStr col_name;
		CXStr col_qty;
		DWORD color = 0xFFFFFFFF;

		if (!item) {
			if (m_open_page == 9) {
				if (slot == 81) col_name = "<Empty Primary Proc Slot>";
				else if (slot == 82) col_name = "<Empty Secondary Proc Slot>";
				else if (slot == 83) col_name = "<Empty Ranged Proc Slot>";
				else if (slot == 84) col_name = "<Empty Foci/Skill Mod 1>";
				else if (slot == 85) col_name = "<Empty Foci/Skill Mod 2>";
				else if (slot == 86) col_name = "<Empty Foci/Skill Mod 3>";
				else col_name = "<Empty Foci/Skill Mod 4>";
			} else {
				col_name = "<Empty Vault Slot>";
			}
			color = 0xFFA0A0A0;
		} else {
			col_name = item->name.c_str();
			if (item->bag_slots > 0) {
				char qty[32];
				sprintf_s(qty, sizeof(qty), "%d items", CountBagItems(item->bag_contents));
				col_qty = qty;
			} else if (item->charges > 1) {
				char qty[16];
				sprintf_s(qty, sizeof(qty), "%d", item->charges);
				col_qty = qty;
			}
			if (item->nodrop) {
				color = 0xFFFF4040;
			}
		}

		int index = m_pVaultList->AddString("", color, (uint32_t)slot, 0);
		if (index == -1) {
			continue;
		}
		m_pVaultList->SetItemText(index, 1, &col_slot);
		m_pVaultList->SetItemText(index, 2, &col_name);
		m_pVaultList->SetItemText(index, 3, &col_qty);
	}
}

const VaultItemData* VaultWnd::FindSlot(int slot) const {
	for (size_t i = 0; i < m_items.size(); ++i) {
		if (m_items[i].slot == slot) {
			return &m_items[i];
		}
	}
	return nullptr;
}

const HoardItemData* VaultWnd::FindHoardItem(const std::vector<HoardItemData>& items, uint32_t item_id) const {
	for (size_t i = 0; i < items.size(); ++i) {
		if (items[i].item_id == item_id) {
			return &items[i];
		}
	}
	return nullptr;
}

void VaultWnd::PopulateHoardList(const std::vector<HoardItemData>& items, const char* empty_text) {
	if (!m_pVaultList) {
		return;
	}
	m_pVaultList->DeleteAll();

	// The server sends the whole hoard (one row per distinct stack, bounded by the
	// hoard-capacity rules), so this is one scrolling list: no page slicing and no
	// empty-slot placeholders. The row's data slot carries the item id - the withdraw
	// command is keyed by item id, not position.
	if (items.empty()) {
		CXStr col_empty(empty_text);
		int index = m_pVaultList->AddString("", 0xFFA0A0A0, 0, 0);
		if (index != -1) {
			m_pVaultList->SetItemText(index, 2, &col_empty);
		}
		return;
	}

	for (size_t i = 0; i < items.size(); ++i) {
		const HoardItemData& item = items[i];

		char slot_text[16];
		sprintf_s(slot_text, sizeof(slot_text), "%d", item.slot);

		CXStr col_slot(slot_text);
		CXStr col_name(item.name.c_str());
		CXStr col_qty;
		DWORD color = 0xFFFFFFFF;
		if (item.nodrop) {
			color = 0xFFFF4040;
		}

		char qty[24];
		sprintf_s(qty, sizeof(qty), "x%d", item.qty);
		col_qty = qty;

		int index = m_pVaultList->AddString("", color, item.item_id, 0);
		if (index == -1) {
			continue;
		}
		m_pVaultList->SetItemText(index, 1, &col_slot);
		m_pVaultList->SetItemText(index, 2, &col_name);
		m_pVaultList->SetItemText(index, 3, &col_qty);
	}
}

void VaultWnd::UpdateDescription() {
	if (!m_pDescriptionLabel) {
		return;
	}

	CXStr text("");
	if (m_pVaultList) {
		int sel = m_pVaultList->GetCurSel();
		if (sel != -1) {
			if (m_view == VaultView::Craft || m_view == VaultView::Tome) {
				// Hoard rows key on item id, not vault slot; the active tab picks the vector.
				const std::vector<HoardItemData>& items = (m_view == VaultView::Craft)
					? m_craft_items : m_tome_items;
				const HoardItemData* item = FindHoardItem(items, (uint32_t)m_pVaultList->GetItemData(sel));
				if (item) {
					char desc[256];
					if (m_view == VaultView::Craft) {
						sprintf_s(desc, sizeof(desc), "%s - %d in craft hoard", item->name.c_str(), item->qty);
					} else {
						sprintf_s(desc, sizeof(desc), "%s - x%d in tome hoard", item->name.c_str(), item->qty);
					}
					text = desc;
				}
			} else {
			const VaultItemData* item = FindSlot((int)m_pVaultList->GetItemData(sel));
			if (item) {
				if (item->bag_slots > 0 && !item->bag_contents.empty()) {
					// Dual format, decided by field count per '~' group: the current server
					// sends "item:qty:icon:bag slot:name" (4 colons, bag slot 0-based); a
					// pre-v375 server sent "item:name:charges:icon" (3 colons).
					std::string desc = "Contains: ";
					size_t pos = 0;
					bool first_group = true;
					while (pos <= item->bag_contents.size()) {
						size_t tilde = item->bag_contents.find('~', pos);
						std::string group = item->bag_contents.substr(pos,
							(tilde == std::string::npos) ? std::string::npos : (tilde - pos));
						size_t colon[5];
						int ncols = 0;
						for (size_t sc = group.find(':'); sc != std::string::npos && ncols < 5; sc = group.find(':', sc + 1)) {
							colon[ncols++] = sc;
						}
						std::string gname;
						int gcharges = 0;
						if (ncols >= 4) {
							// new: item:qty:icon:bagslot:name
							gname = group.substr(colon[3] + 1);
							gcharges = atoi(group.substr(colon[0] + 1, colon[1] - colon[0] - 1).c_str());
						} else if (ncols == 3) {
							// old: item:name:charges:icon
							gname = group.substr(colon[0] + 1, colon[1] - colon[0] - 1);
							gcharges = atoi(group.c_str() + colon[2] + 1);
						}
						if (!gname.empty()) {
							if (!first_group) {
								desc += ", ";
							}
							char qty[24];
							sprintf_s(qty, sizeof(qty), " x%d", gcharges > 0 ? gcharges : 1);
							desc += gname + qty;
							first_group = false;
						}
						if (tilde == std::string::npos) {
							break;
						}
						pos = tilde + 1;
					}
					text = desc.c_str();
					} else if (item->charges > 1) {
						char desc[256];
						sprintf_s(desc, sizeof(desc), "%s (charges: %d)", item->name.c_str(), item->charges);
						text = desc;
					} else {
						text = item->name.c_str();
					}
				}
			}
			}
		}
		// The label is the description line; the titlebar belongs to the tab (set by the
		// OPEN handlers), so never write row text there.
		((CXWnd*)m_pDescriptionLabel)->SetWindowTextA(text);
}

void VaultWnd::SendServerCommand(const char* format, ...) {
	char buffer[512];
	va_list args;
	va_start(args, format);
	_vsnprintf_s(buffer, sizeof(buffer), _TRUNCATE, format, args);
	va_end(args);
	buffer[sizeof(buffer) - 1] = '\0';

	if (pEverQuest && pLocalPlayer) {
		pEverQuest->InterpretCmd((EQPlayer*)pLocalPlayer, buffer);
	}
}

int VaultWnd::WndNotification(CXWnd* pWnd, unsigned int Message, void* data) {
	if (Message == XWM_LCLICK) {
		if (m_pVaultList && pWnd == (CXWnd*)m_pVaultList) {
			UpdateDescription();
		}
		else if (m_pDepositButton && pWnd == (CXWnd*)m_pDepositButton) {
			if (m_view == VaultView::Craft) {
				// The hoard takes whatever is on the cursor; no row selection needed.
				SendServerCommand("#craft_deposit");
			} else if (m_view == VaultView::Tome) {
				// Same for the tome: anything on the cursor goes into it.
				SendServerCommand("#tome_deposit");
			} else if (m_pVaultList) {
				int sel = m_pVaultList->GetCurSel();
				if (sel != -1) {
					SendServerCommand("#vault_deposit %d", (int)m_pVaultList->GetItemData(sel));
				} else {
					WriteChatf("[Vault] Select a slot first, then put the item on your cursor.");
				}
			}
		}
		else if (m_pWithdrawButton && pWnd == (CXWnd*)m_pWithdrawButton) {
			if (m_view == VaultView::Craft) {
				if (m_pVaultList) {
					int sel = m_pVaultList->GetCurSel();
					if (sel != -1) {
						uint32_t item_id = (uint32_t)m_pVaultList->GetItemData(sel);
						if (item_id && FindHoardItem(m_craft_items, item_id)) {
							// Withdraw is keyed by item id: it delivers a full stack
							// (stack-size units) of that one hoard row.
							SendServerCommand("#craft_withdraw %u", item_id);
						}
					} else {
						WriteChatf("[Vault] Select a stack to withdraw first.");
					}
				}
			} else if (m_view == VaultView::Tome) {
				if (m_pVaultList) {
					int sel = m_pVaultList->GetCurSel();
					if (sel != -1) {
						uint32_t item_id = (uint32_t)m_pVaultList->GetItemData(sel);
						if (item_id && FindHoardItem(m_tome_items, item_id)) {
							// Same key as the craft hoard: item id, full stack.
							SendServerCommand("#tome_withdraw %u", item_id);
						}
					} else {
						WriteChatf("[Vault] Select a stack to withdraw first.");
					}
				}
			} else if (m_pVaultList) {
				int sel = m_pVaultList->GetCurSel();
				if (sel != -1) {
					int slot = (int)m_pVaultList->GetItemData(sel);
					if (FindSlot(slot)) {
						SendServerCommand("#vault_withdraw %d", slot);
					}
				} else {
					WriteChatf("[Vault] Select an item to withdraw first.");
				}
			}
		}
		else if (m_pBankButton && pWnd == (CXWnd*)m_pBankButton) {
			// The RoF2 client only opens the native bank window itself when a banker is
			// right-clicked; a server-sent OP_BankerChange alone does not open it (stock
			// EQEmu never sends one - the client drives). Activate it here exactly like
			// the original add-on did (it imported CBankWnd__Activate / ppBankWnd), then
			// let the server authorize vault-bank moves and send current coin balances.
			if (ppBankWnd && *ppBankWnd) {
				(*ppBankWnd)->Activate((EQPlayer*)pLocalPlayer);
			}
			else {
				WriteChatf("[Vault] The bank window is not available yet - reload the UI or re-zone once.");
			}
			SendServerCommand("#vault_bank");
		}
		else if (m_pMerchantButton && pWnd == (CXWnd*)m_pMerchantButton) {
			SendServerCommand("#vault_merchant");
		}
		else if (m_pCraftButton && pWnd == (CXWnd*)m_pCraftButton) {
			// The Craft tab: ask for the last viewed hoard page (the CRAFTDATA burst that
			// comes back switches the window into craft view).
			SendServerCommand("#craft_page %d", m_craft_page > 0 ? m_craft_page : 1);
		}
		else if (m_pTomeButton && pWnd == (CXWnd*)m_pTomeButton) {
			// The Tome tab: same handshake, its burst answers with TOMESDATA.
			SendServerCommand("#tome_page %d", m_tome_page > 0 ? m_tome_page : 1);
		}
		else if (m_pPrevButton && pWnd == (CXWnd*)m_pPrevButton) {
			// The arrows belong to the Craft Hoard only; the Tome has no paging.
			if (m_view == VaultView::Craft && m_craft_page > 1) {
				SendServerCommand("#craft_page %d", m_craft_page - 1);
			}
		}
		else if (m_pNextButton && pWnd == (CXWnd*)m_pNextButton) {
			if (m_view == VaultView::Craft) {
				// A whole-hoard server ignores the number and re-sends the whole list, so this
				// is a refresh there; a paged server still turns it into the next page.
				SendServerCommand("#craft_page %d", m_craft_page + 1);
			}
		}
		else if (pWnd) {
			for (int i = 0; i < 10; ++i) {
				if (m_pPageButtons[i] && pWnd == (CXWnd*)m_pPageButtons[i]) {
					// In the Craft/Tome views these are still the vault's tabs - clicking one
					// goes back to the vault (the VAULTDATA burst clears the view on arrival).
					SendServerCommand("#vault_page %d", i + 1);
					break;
				}
			}
		}
	}
	return CSidlScreenWnd::WndNotification(pWnd, Message, data);
}
