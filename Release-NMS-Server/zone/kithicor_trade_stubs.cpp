// EQS: the Field-of-Scale-only original-transform / message-admission / food-delivery
// runtime is intentionally not ported (EQS has no Field of Scale content). These
// stubs keep the Kithicor + DoDH writer linkage complete while disabling those
// branches; the FoS hook entry points in the shared files stay skipped.
//
// Do NOT define the Kithicor/DoDH symbols here: OriginalTradeTransforms::OriginalAccept,
// Pending, PollPending, ResumeKnownDecision, AfterCompleteDelete, DeclineOriginalMessageTrade,
// OriginalMessageAdmission::FindForNativeSelection and OriginalTradeFood::* are defined
// in zone/kithicor_poison_trade.inc (included by trading.cpp).
#include "original_trade_transform_hooks.h"
#include "original_message_admission.h"
#include "sod_food_delivery.h"

namespace {
// No Field of Scale food task is reachable: SodFoodDelivery::ClaimsOffer() always
// refuses, so RecipeHooks() is never reached by an enabled path.
class DisabledSemanticRecipe final : public OriginalTradeWriter::SemanticRecipe {
public:
	std::optional<OriginalTradeWriter::Snapshot> SnapshotOriginalOffer(
		Client&, NPC&, const OriginalTradeWriter::Lease&, ZoneDatabase&) override
	{
		return std::nullopt;
	}
	bool PrepareIntent(ZoneDatabase&, const OriginalTradeWriter::Intent&) override { return false; }
	bool CommitDebitAndProgress(ZoneDatabase&, const OriginalTradeWriter::Intent&) override { return false; }
	OriginalTradeWriter::Ack AcknowledgeProgress(
		Client&, NPC&, const OriginalTradeWriter::CommittedAndSettled&) override
	{
		return OriginalTradeWriter::Ack::ReconciliationRequired;
	}
	bool MarkReturned(ZoneDatabase&, const OriginalTradeWriter::ConfirmedFullReturn&) override { return false; }
};
}

namespace OriginalTradeTransforms {
bool ClaimsOffer(Client&, NPC&) { return false; }
std::optional<EQEmu::SharedCore::OriginalTradeTransform::Context> SnapshotOriginal(
	Client&, NPC&, const OriginalTransformNative::Lease&, ZoneDatabase&)
{
	return std::nullopt;
}
void SubmitSharedSameRequest(
	const std::string&, const EQEmu::SharedCore::OriginalTradeTransform::Context&)
{
}
bool Acknowledge(Client&, const Committed&) { return false; }
}

namespace OriginalMessageAdmission {
void OpenNativeSelector(Client&, NPC&, const Prepared&) {}
bool DeclineUnsubmitted(
	Client&, const std::string&, const EQEmu::SharedCore::OriginalTradeTransform::Context&)
{
	return false;
}
}

namespace SodFoodDelivery {
bool ClaimsOffer(Client&, NPC&) { return false; }
OriginalTradeWriter::SemanticRecipe& RecipeHooks()
{
	static DisabledSemanticRecipe recipe;
	return recipe;
}
}
