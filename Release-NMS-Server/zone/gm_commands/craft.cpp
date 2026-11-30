#include "../client.h"
#include "../nms_craft_hoard.h"

void command_craft_page(Client *c, const Seperator *sep)
{
	int page = 1;
	if (sep->IsNumber(1)) {
		page = Strings::ToInt(sep->arg[1]);
	}
	NmsCraftHoardHandlePage(c, page);
}

void command_craft_deposit(Client *c, const Seperator *sep)
{
	(void) sep;
	NmsCraftHoardHandleDeposit(c);
}

void command_craft_withdraw(Client *c, const Seperator *sep)
{
	if (!sep->IsNumber(1)) {
		c->Message(Chat::White, "Usage: #craft_withdraw [item_id]");
		return;
	}
	NmsCraftHoardHandleWithdraw(c, Strings::ToUnsignedInt(sep->arg[1]));
}
