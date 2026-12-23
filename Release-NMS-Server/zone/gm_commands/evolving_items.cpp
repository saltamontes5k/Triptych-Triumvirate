#include "../client.h"
#include "../command.h"
#include "../../common/evolving_items.h"

namespace {
	void ShowEvolveTimer(Client *c, const EQ::ItemInstance *value)
	{
		if (!c || !value) {
			return;
		}

		auto &timers = value->GetTimers();
		auto timer_it = timers.find("evolve");
		if (timer_it == timers.end()) {
			c->Message(Chat::Yellow, "Timer | none");
			return;
		}

		c->Message(
			Chat::Yellow,
			fmt::format("Timer | {}", timer_it->second.Enabled()).c_str()
		);
		c->Message(
			Chat::Yellow,
			fmt::format("Timer Remaining | {}", timer_it->second.GetRemainingTime()).c_str()
		);
	}
}

void command_evolvingitems(Client *c, const Seperator *sep)
{
	const uint16 arguments = sep->argnum;
	if (!arguments) {
		SendEvolvingItemsSubCommands(c);
		return;
	}

	Client* t = c;
	if (c->GetTarget() && c->GetTarget()->IsClient()) {
		t = c->GetTarget()->CastToClient();
	}

	const bool is_item   = !strcasecmp(sep->arg[1], "item");
	const bool is_target = !strcasecmp(sep->arg[1], "target");

	if (!is_item && !is_target) {
		SendEvolvingItemsSubCommands(c);
		return;
	}

	if (is_target) {
		if (arguments > 1) {
			c->Message(Chat::White, "Usage: #evolve target");
		} else {
			c->Message(Chat::Red, "Worn Items");
			const auto &evolve_cache = EvolvingItemsManager::Instance()->GetEvolvingItemsCache();
			for (auto const &[key, value]: t->GetInv().GetWorn()) {
				if (!value || !value->IsEvolving()) {
					continue;
				}

				auto cache_it = evolve_cache.find(value->GetID());
				if (cache_it == evolve_cache.end()) {
					c->Message(Chat::Yellow, fmt::format("Evolving Items | {:0d} (no items_evolving_details row)", value->GetID()).c_str());
					continue;
				}
				const auto &item = cache_it->second;
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Evolving Items | {:0d}",
						value->GetID()
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Unique ID | {:0d}",
						value->GetEvolveUniqueID()
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Final Item ID | {:0d}",
						value->GetEvolveFinalItemID()
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Activated | {}",
						value->GetEvolveActivated() ? "Yes" : "No"
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Equipped | {}",
						value->GetEvolveEquipped() ? "Yes" : "No"
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Current Amount | {:0d}",
						value->GetEvolveCurrentAmount()
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Required Amount | {:0d}",
						item.required_amount
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Progression (%) | {:.2f}",
						value->GetEvolveProgression()
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Type | {}",
						item.type
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Subtype | {}",
						item.sub_type
					).c_str()
				);
				ShowEvolveTimer(c, value);
			}

			c->Message(Chat::Red, "Socketed Augments");
			for (auto const &[worn_slot, worn_inst] : t->GetInv().GetWorn()) {
				if (!worn_inst) {
					continue;
				}

				for (uint8 s = EQ::invaug::SOCKET_BEGIN; s <= EQ::invaug::SOCKET_END; s++) {
					EQ::ItemInstance *aug = worn_inst->GetAugment(s);
					if (!aug || !aug->IsEvolving()) {
						continue;
					}

					c->Message(
						Chat::Yellow,
						fmt::format(
							"Evolving Items | {:0d} (socket {} of worn slot {})",
							aug->GetID(),
							s,
							worn_slot
						).c_str()
					);
					c->Message(Chat::Yellow, fmt::format("Unique ID | {:0d}", aug->GetEvolveUniqueID()).c_str());
					c->Message(Chat::Yellow, fmt::format("Activated | {}", aug->GetEvolveActivated() ? "Yes" : "No").c_str());
					c->Message(Chat::Yellow, fmt::format("Current Amount | {:0d}", aug->GetEvolveCurrentAmount()).c_str());
					c->Message(Chat::Yellow, fmt::format("Progression (%) | {:.2f}", aug->GetEvolveProgression()).c_str());
				}
			}

			c->Message(Chat::Red, "Personal Items");
			for (auto const &[key, value]: t->GetInv().GetPersonal()) {
				if (!value || !value->IsEvolving()) {
					continue;
				}

				auto cache_it = evolve_cache.find(value->GetID());
				if (cache_it == evolve_cache.end()) {
					c->Message(Chat::Yellow, fmt::format("Evolving Items | {:0d} (no items_evolving_details row)", value->GetID()).c_str());
					continue;
				}
				const auto &item = cache_it->second;
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Evolving Items | {:0d}",
						value->GetID()
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Unique ID | {:0d}",
						value->GetEvolveUniqueID()
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Final Item ID | {:0d}",
						value->GetEvolveFinalItemID()
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Activated | {}",
						value->GetEvolveActivated() ? "Yes" : "No"
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Equipped | {}",
						value->GetEvolveEquipped() ? "Yes" : "No"
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Current Amount | {:0d}",
						value->GetEvolveCurrentAmount()
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Required Amount | {:0d}",
						item.required_amount
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Progression (%) | {:.2f}",
						value->GetEvolveProgression()
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Type | {}",
						item.type
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Subtype | {}",
						item.sub_type
					).c_str()
				);
				ShowEvolveTimer(c, value);
			}
		}
	} else if (is_item) {
		if (arguments > 2) {
			c->Message(Chat::White, "Usage: #evolve item item_id");
		} else if (sep->IsNumber(2)) {
			auto item_id = Strings::ToUnsignedInt(sep->arg[2]);
			// Augments resolve through the socket walk: HasItem answers them with a
			// sentinel that GetItem cannot turn into an instance.
			auto item    = c->FindEvolvingItemInstance(item_id);
			if (item) {
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Evolving Items | {:0d}",
						item->GetID()
					).c_str()
				);
				if (c->GetInv().HasItem(item_id) == EQ::invslot::SLOT_AUGMENT_GENERIC_RETURN) {
					c->Message(Chat::Yellow, "Location | socketed augment");
				} else {
					c->Message(
						Chat::Yellow,
						fmt::format(
							"Slot | {:0d}",
							c->GetInv().HasItem(item_id)
						).c_str()
					);
				}
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Activated | {}",
						item->GetEvolveActivated() ? "Yes" : "No"
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Equipped | {}",
						item->GetEvolveEquipped() ? "Yes" : "No"
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Unique ID | {:0d}",
						item->GetEvolveUniqueID()
					).c_str()
				);
				c->Message(
					Chat::Yellow,
					fmt::format(
						"Progression (%) | {:.2f}",
						item->GetEvolveProgression()
					).c_str()
				);
				ShowEvolveTimer(c, item);
			} else {
				c->Message(
					Chat::Red,
					fmt::format(
						"Item {} could not be found in your inventory.",
						item_id
					).c_str()
				);
			}
		} else {
			SendEvolvingItemsSubCommands(c);
		}
	}
}

void SendEvolvingItemsSubCommands(Client *c)
{
	c->Message(Chat::White, "#evolve item item_id (Shows evolve values within the iteminstance)");
	c->Message(
		Chat::White,
		"#evolve target (Shows evolve values within the target's cache - Must have a player target selected.)"
	);
}
