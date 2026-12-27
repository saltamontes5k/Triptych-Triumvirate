#include "../client.h"
#include "../../common/housing/admission_guard.h"
#include "../../common/repositories/account_repository.h"

void command_delacct(Client *c, const Seperator *sep)
{
	auto arguments = sep->argnum;
	if (!arguments) {
		c->Message(Chat::White, "Format: #delacct [Account ID|Account Name]");
		return;
	}

	uint32 account_id = 0;
	std::string account_name;

	if (sep->IsNumber(1)) {
		account_id = Strings::ToUnsignedInt(sep->arg[1]);
		auto a = AccountRepository::FindOne(content_db, account_id);
		if (!a.id) {
			c->Message(
				Chat::White,
				fmt::format(
					"Account ID {} does not exist or is invalid.",
					account_id
				).c_str()
			);
			return;
		}

		account_name = a.name;
	} else {
		account_name = sep->arg[1];
		auto a = AccountRepository::GetWhere(
			content_db,
			fmt::format(
				"`name` = '{}'",
				account_name
			)
		);

		if (a.empty() || !a[0].id) {
			c->Message(
				Chat::White,
				fmt::format(
					"Account {} does not exist or is invalid.",
					account_name
				).c_str()
			);
			return;
		}

		account_id = a[0].id;
	}

	struct CharacterRef {
		uint32 id = 0;
		std::string name;
	};
	std::vector<CharacterRef> characters;
	auto character_rows = database.QueryDatabase(
		fmt::format(
			"SELECT `id`, `name` FROM `character_data` WHERE `account_id` = {} AND `deleted_at` IS NULL ORDER BY `id`",
			account_id
		),
		false
	);
	if (!character_rows.Success()) {
		c->Message(Chat::Red, fmt::format("Could not inspect characters for account {} ({}).", account_name, account_id).c_str());
		return;
	}
	for (auto row : character_rows) {
		CharacterRef character;
		character.id = Strings::ToUnsignedInt(row[0]);
		character.name = row[1] ? row[1] : "";
		characters.push_back(std::move(character));
	}

	// Refuse before changing anything if a character cannot be deleted. Account
	// removal alone leaves character_data/housing rows with a dangling account.
	for (const auto &character : characters) {
		auto admission = Housing::CheckHousingCharacterMaintenance(
			database, character.id, RuleB(Housing, EnablePlayerHousing)
		);
		if (admission != Housing::InventoryAdmission::Allowed) {
			c->Message(
				Chat::Red,
				fmt::format(
					"Cannot delete account {}: character {} ({}) has live housing or inventory state (code {}). Delete the character or clear its housing first.",
					account_name,
					character.name,
					character.id,
					static_cast<int>(admission)
				).c_str()
			);
			return;
		}
	}

	for (const auto &character : characters) {
		if (!database.DeleteCharacter(character.name)) {
			c->Message(
				Chat::Red,
				fmt::format(
					"Failed to delete character {} ({}); account {} was not deleted.",
					character.name,
					character.id,
					account_name
				).c_str()
			);
			return;
		}
	}

	if (!AccountRepository::DeleteOne(content_db, account_id)) {
		c->Message(
			Chat::White,
			fmt::format(
				"Failed to delete account {} ({}).",
				account_name,
				account_id
			).c_str()
		);
		return;
	}

	c->Message(
		Chat::White,
		fmt::format(
			"Successfully deleted account {} ({}) and {} character{}.",
			account_name,
			account_id,
			characters.size(),
			characters.size() == 1 ? "" : "s"
		).c_str()
	);
}

