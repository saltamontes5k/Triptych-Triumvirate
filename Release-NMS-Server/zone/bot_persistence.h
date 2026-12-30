#pragma once

#include "../common/timer.h"
#include <algorithm>
#include <cstdint>
#include <limits>

namespace BotPersistence {
	// Triptych disables SavePetStats. Do not turn that deliberate opt-out
	// into a failed character snapshot for every pet class.
	inline constexpr bool SavePetSnapshots = false;

	inline void Schedule(Timer &timer, int seconds)
	{
		if (seconds <= 0) {
			if (timer.Enabled()) timer.Disable();
			return;
		}
		const auto duration = static_cast<uint32_t>((std::min)(
			static_cast<uint64_t>(seconds) * 1000, uint64_t{UINT32_MAX}));
		if (!timer.Enabled() || timer.GetDuration() != duration) timer.Start(duration);
	}

	// bot_timers.recast_time is unsigned. Version 1 uses its top bit to
	// identify remaining milliseconds, independent of either process clock.
	// Timer expiry pauses offline. Legacy rows contain no recoverable epoch.
	inline constexpr uint32_t RemainingV1 = 1u << 31;

	inline uint32_t Remaining(uint32_t deadline, uint32_t recast, uint32_t now)
	{
		return deadline > now ? (std::min)(deadline - now, recast) : 0;
	}

	inline uint32_t Restore(uint32_t stored, uint32_t tagged_recast, uint32_t now)
	{
		const auto recast = tagged_recast & ~RemainingV1;
		// For a legacy active row, conservatively apply one full cooldown on
		// first load. Only tagged values are interpreted as remaining time.
		const auto remaining = tagged_recast & RemainingV1 ? (std::min)(stored, recast) : recast;
		if (!stored || !remaining) return 0;
		return now + (std::min)(remaining, UINT32_MAX - now);
	}
}
