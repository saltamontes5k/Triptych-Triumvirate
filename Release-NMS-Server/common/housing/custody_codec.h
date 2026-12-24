#pragma once
// H1 bridge header. The full upstream wrapper also includes live_item_service.h;
// that arrives with the housing runtime port. Shared_core owns the codec now.
#include "../shared_core/custody_codec.h"
namespace Housing { namespace CustodyCodec = EQEmu::SharedCore::InventoryCodec; }
