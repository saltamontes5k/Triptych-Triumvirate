#include "../client.h"
#include "../zone.h"
#include "../../common/repositories/character_data_repository.h"
#include "../../common/events/player_events.h"
#include "../../common/events/player_event_logs.h"
#include "../questmgr.h"
#include <algorithm> // For std::transform

extern QueryServ* QServ;

static bool SoulmarkTextAllowed(const std::string& text) {
    if (text.empty() || text.size() > 250) {
        return false;
    }

    for (const unsigned char ch : text) {
        if (ch == '<' || ch == '>' || ch == '&') {
            return false;
        }

        if (ch < 32 && ch != '\t') {
            return false;
        }
    }

    return true;
}

void command_soulmark(Client *c, const Seperator *sep)
{
    int arguments = sep->argnum;
    if (arguments < 2) {  // Expecting at least 3 arguments to include reason
        c->Message(Chat::White, "Insufficient Number of Arguments");
        c->Message(Chat::White, "Usage: #soulmark [Add/Remove] [Character] [Reason]");
        return;
    }

    std::string action = sep->arg[1];
    std::string character_name = sep->arg[2];

    // Convert action to lowercase to make the comparison case-insensitive
    std::transform(action.begin(), action.end(), action.begin(), ::tolower);

    // Check if action is valid
    if (action != "add" && action != "remove") {
        c->Message(Chat::White, "Invalid Action Verb");
        c->Message(Chat::White, "Usage: #soulmark [Add/Remove] [Character] [Reason]");
        return;
    }

    if (action == "add" && arguments <= 2) {
        c->Message(Chat::White, "Insufficient Number of Arguments");
        c->Message(Chat::White, "Usage: #soulmark [Add/Remove] [Character] [Reason]");
        return;
    }

    // Concatenate all arguments from sep->arg[3] onwards to form the reason string
    std::string reason;
    for (int i = 3; i <= arguments; i++) {
        if (i > 3) {
            reason += " ";
        }
        reason += sep->arg[i];
    }

    if (action == "add" && reason.empty()) {
        c->Message(Chat::White, "Reason is a required argument");
        c->Message(Chat::White, "Usage: #soulmark [Add/Remove] [Character] [Reason]");
        return;
    }

    const auto& l = CharacterDataRepository::GetWhere(
        database,
        fmt::format(
            "`name` = '{}'",
            Strings::Escape(character_name)
        )
    );

    if (l.empty()) {
        c->Message(Chat::White, "Unable to find character %s", Strings::Escape(character_name).c_str());
        return;
    }

    auto& e = l.front();
    auto account_id = e.account_id;

    PlayerEvent::SoulmarkChangeEvent event{};
    event.action = action;
    event.target_account_id = account_id;
    event.target_account = "";
    event.target_character = e.name;
    event.original_gm_account_id = 0;
    event.original_gm_name = "";
    event.actor_account_id = c->AccountID();
    event.actor_character_id = c->CharacterID();
    event.actor_name = c->GetName();
    event.soulmark_type = 2; // warning
    event.old_revision = 0;
    event.new_revision = 1;
    event.old_text = "";
    event.new_text = action == "add" ? reason : "";

    if (action == "add") {
        if (!SoulmarkTextAllowed(reason)) {
            c->Message(Chat::White, "Reason must be 1-250 characters without markup or control characters");
            return;
        }

        auto results = database.QueryDatabase(fmt::format(
            "INSERT INTO `account_soulmarks` "
            "(`account_id`, `character_id`, `character_name`, `gm_account_id`, `gm_character_id`, `gm_character_name`, `type`, `text`, `created_at`, `revision`) "
            "VALUES ({}, {}, '{}', {}, {}, '{}', 2, '{}', NOW(), 1)",
            account_id,
            e.id,
            Strings::Escape(e.name),
            c->AccountID(),
            c->CharacterID(),
            Strings::Escape(c->GetName()),
            Strings::Escape(reason)
        ));

        if (!results.Success()) {
            c->Message(Chat::Red, "Soulmark insert failed for %s (AccountID: %d).", character_name.c_str(), account_id);
            return;
        }

        event.soulmark_id = static_cast<uint64>(results.LastInsertedID());

        c->Message(Chat::White, "Soulmark added to %s (AccountID: %d) Reason: %s.", character_name.c_str(), account_id, reason.c_str());
    } else {
        auto results = database.QueryDatabase(fmt::format(
            "UPDATE `account_soulmarks` SET `deleted_at` = NOW() "
            "WHERE `account_id` = {} AND `type` = 2 AND `deleted_at` IS NULL",
            account_id
        ));

        if (!results.Success()) {
            c->Message(Chat::Red, "Soulmark removal failed for %s (AccountID: %d).", character_name.c_str(), account_id);
            return;
        }

        if (results.RowsAffected() == 0) {
            c->Message(Chat::White, "Soulmark not found for %s (AccountID: %d) to remove.", character_name.c_str(), account_id);
            return;
        }

        c->Message(Chat::White, "Soulmark removed from %s (AccountID: %d).", character_name.c_str(), account_id);
    }

    RecordPlayerEventLogWithClient(
        c,
        PlayerEvent::SOULMARK_CHANGE,
        event
    );

    zone->SendDiscordMessage("admin", fmt::to_string(c->GetCleanName()) + " " + action + "ed Soulmark for " + character_name + " (AccountID: " + std::to_string(account_id) + "). Reason: " + reason);
}
