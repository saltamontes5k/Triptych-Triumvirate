#include "../../client.h"
#include "../../entity.h"
#include "../../object.h"

#include <algorithm>
#include <vector>

// Read-only ground-object listing for headless clients: the ground-spawn
// packet carries only the model, so item id -> entity id has to come from the
// server.  Legacy clients ignore the command.
void ShowGroundSpawns(Client *c, const Seperator *sep)
{
	const bool   has_filter = sep->argnum >= 2 && sep->IsNumber(2);
	const uint32 filter_id  = has_filter ? Strings::ToUnsignedInt(sep->arg[2]) : 0;

	std::vector<Object *> objects;
	objects.reserve(entity_list.GetObjectList().size());
	for (const auto &[id, object] : entity_list.GetObjectList()) {
		if (!object || (has_filter && object->GetItemID() != filter_id)) {
			continue;
		}
		objects.push_back(object);
	}

	std::sort(
		objects.begin(),
		objects.end(),
		[](const Object *a, const Object *b) {
			return a->GetID() < b->GetID();
		}
	);

	for (Object *object : objects) {
		const char *model = object->GetModelName();
		c->Message(
			Chat::White,
			fmt::format(
				"Object {} | Item {} | Model {} | X {:.2f} Y {:.2f} Z {:.2f}",
				object->GetID(),
				object->GetItemID(),
				model ? model : "",
				object->GetX(),
				object->GetY(),
				object->GetZ()
			).c_str()
		);
	}

	c->Message(
		Chat::White,
		fmt::format(
			"{} ground spawn{} found{}.",
			objects.size(),
			objects.size() != 1 ? "s" : "",
			has_filter ? fmt::format(" for item {}", filter_id) : ""
		).c_str()
	);
}
