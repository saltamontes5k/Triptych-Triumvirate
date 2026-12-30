#include "../worlddb.h"
#include "../../common/rulesys.h"
#include "../../common/database/database_update.h"

void WorldserverCLI::BotsEnable(int argc, char **argv, argh::parser &cmd, std::string &description)
{
	description = "Bootstraps bot tables and enables bots";

	if (cmd[{"-h", "--help"}]) {
		return;
	}

	// F156 (Russianranger/Triptych-Triumvirate): the update creates the tables from the
	// copy built into the server and migrates them. The rule is saved last, so after a
	// failure bots stay off and the server starts. Without the internet, the download used
	// before left the rule on and no tables.
	RuleManager::Instance()->SetRule("Bots:Enabled", "true");

	DatabaseUpdate update;
	if (!update.SetDatabase(&database)
		->SetContentDatabase(&content_db)
		->SetFailOnDumpFailure(false)
		->CheckDbUpdates()) {
		LogError("The bot tables could not be set up, bots stay off");
		std::exit(EXIT_FAILURE);
	}

	LogInfo("Enabling bots");
	LogInfo("Setting rule Bots:Enabled to true");
	RuleManager::Instance()->SetRule("Bots:Enabled", "true", &database, true, true);
}
