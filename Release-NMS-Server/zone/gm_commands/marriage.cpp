#include "../client.h"
#include "../nms_marriage.h"
#include "../entity.h"

#include <fmt/format.h>

// #marry -- GM officiant. Marries either two named players or the GM's target
// and one named player. Both must be in this zone; the ceremony itself is
// roleplay, this only stamps the bond.
void command_marry(Client *c, const Seperator *sep)
{
	Client *first  = nullptr;
	Client *second = nullptr;

	if (sep->argnum >= 2 && !sep->IsNumber(1) && !sep->IsNumber(2)) {
		first  = entity_list.GetClientByName(sep->arg[1]);
		second = entity_list.GetClientByName(sep->arg[2]);
	} else if (sep->argnum == 1 && !sep->IsNumber(1)) {
		Mob *target = c->GetTarget();
		if (target && target->IsClient()) {
			first = target->CastToClient();
		}
		second = entity_list.GetClientByName(sep->arg[1]);
	}

	if (!first || !second) {
		c->Message(Chat::White, "Usage: #marry <player_one> <player_two>");
		c->Message(Chat::White, "Usage: #marry <player_name> (with the other player targeted)");
		c->Message(Chat::White, "Both players must be in your zone.");
		return;
	}

	if (Marriage::Marry(first, second)) {
		c->Message(
			Chat::Yellow,
			fmt::format(
				"Married {} and {}.",
				first->GetCleanName(),
				second->GetCleanName()
			).c_str()
		);
	}
}

// /divorce and #divorce -- either spouse may start it. Three consecutive runs of
// the same command are required; the second/third must happen within 60 seconds
// and name the same character. GMs may target another player (or name one) to
// divorce them from an absent spouse.
void command_divorce(Client *c, const Seperator *sep)
{
	const bool is_admin = c->Admin() >= AccountStatus::QuestTroupe;

	Client *target = nullptr;

	if (is_admin && sep->argnum >= 1 && !sep->IsNumber(1)) {
		target = entity_list.GetClientByName(sep->arg[1]);
		if (!target) {
			c->Message(Chat::White, fmt::format("Player {} was not found in this zone.", sep->arg[1]).c_str());
			return;
		}
	} else if (is_admin && c->GetTarget() && c->GetTarget()->IsClient()) {
		target = c->GetTarget()->CastToClient();
	} else {
		target = c;
	}

	const uint32 spouse_charid = target->MarriageSpouseCharid()
		? target->MarriageSpouseCharid()
		: Marriage::GetSpouseCharid(target->CharacterID());

	if (!spouse_charid) {
		c->Message(
			Chat::Yellow,
			is_admin && target != c
				? fmt::format("{} is not married.", target->GetCleanName()).c_str()
				: "You are not married."
		);
		Marriage::ClearDivorcePrompt(c);
		return;
	}

	const std::string command = is_admin ? "#divorce" : "/divorce";
	const std::string subject = target == c ? "you" : target->GetCleanName();

	const uint8 step = Marriage::AdvanceDivorcePrompt(c, target);

	switch (step) {
		case 1:
			if (target == c) {
				c->Message(Chat::Yellow, "Divorcing ends the marriage for both of you and cannot be undone.");
			} else {
				c->Message(
					Chat::Yellow,
					fmt::format("Divorcing {} ends the marriage for both characters and cannot be undone.", subject).c_str()
				);
			}
			c->Message(Chat::Yellow, fmt::format("Type {} again to confirm. (1/3)", command).c_str());
			break;
		case 2:
			c->Message(
				Chat::Yellow,
				fmt::format("Final warning: {} will lose the ally con and the wedding gifts. Type {} once more to confirm. (2/3)", subject, command).c_str()
			);
			break;
		case 3:
			Marriage::Divorce(target);
			break;
		default:
			Marriage::ClearDivorcePrompt(c);
			c->Message(Chat::White, fmt::format("Usage: {} [player_name] (3 confirmations)", command).c_str());
			break;
	}
}
