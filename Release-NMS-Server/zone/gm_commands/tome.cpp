#include "../client.h"
#include "../nms_tome_hoard.h"

void command_tome_page(Client *c, const Seperator *sep)
{
	int page = 1;
	if (sep->IsNumber(1)) {
		page = Strings::ToInt(sep->arg[1]);
	}
	NmsTomeHoardHandlePage(c, page);
}

void command_tome_deposit(Client *c, const Seperator *sep)
{
	(void) sep;
	NmsTomeHoardHandleDeposit(c);
}

void command_tome_withdraw(Client *c, const Seperator *sep)
{
	if (!sep->IsNumber(1)) {
		c->Message(Chat::White, "Usage: #tome_withdraw [item_id]");
		return;
	}
	NmsTomeHoardHandleWithdraw(c, Strings::ToUnsignedInt(sep->arg[1]));
}
