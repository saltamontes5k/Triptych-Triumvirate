#include "../client.h"
#include "../petitions.h"

void command_delpetition(Client *c, const Seperator *sep)
{
	if (sep->arg[1][0] == 0 || !sep->IsNumber(1)) {
		c->Message(Chat::White, "Usage: #delpetition (petition number) Type #listpetition for a list");
		return;
	}

	const auto id = Strings::ToInt(sep->arg[1]);

	if (id <= 0) {
		return;
	}

	auto *petitions = PetitionList::Instance();

	petitions->ReadDatabase();

	if (petitions->DeletePetition(static_cast<uint32>(id)) != 0) {
		c->Message(Chat::Red, "Petition %i could not be deleted.", id);
		return;
	}

	c->Message(Chat::White, "Petition %i deleted.", id);

	LogInfo("Delete petition request from [{}], petition number [{}]", c->GetName(), id);
}

