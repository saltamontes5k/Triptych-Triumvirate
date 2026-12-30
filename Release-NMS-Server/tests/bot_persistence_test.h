#pragma once
#include "cppunit/cpptest.h"
#include "../zone/bot_persistence.h"

class BotPersistenceTest : public Test::Suite {
public:
	BotPersistenceTest()
	{
		TEST_ADD(BotPersistenceTest::Reload);
		TEST_ADD(BotPersistenceTest::Cooldown);
	}

	void Reload()
	{
		Timer first(0), second(0);
		for (auto timer : {&first, &second}) {
			for (int i = 0; i < 60; ++i) {
				BotPersistence::Schedule(*timer, 0);
				TEST_ASSERT(!timer->Enabled() && !timer->Check());
			}
			BotPersistence::Schedule(*timer, 300);
			TEST_ASSERT(timer->Enabled() && timer->GetDuration() == 300000);
			timer->Trigger();
			BotPersistence::Schedule(*timer, 300);
			TEST_ASSERT(timer->Check());
			BotPersistence::Schedule(*timer, 0);
			TEST_ASSERT(!timer->Enabled());
			BotPersistence::Schedule(*timer, 300);
			TEST_ASSERT(timer->Enabled() && !timer->Check());
			BotPersistence::Schedule(*timer, -1);
			TEST_ASSERT(!timer->Enabled());
		}
	}

	void Cooldown()
	{
		using namespace BotPersistence;
		const auto saved = Remaining(3660000, 60000, 3610000);
		TEST_ASSERT(saved == 50000);
		TEST_ASSERT(Restore(saved, RemainingV1 | 60000, 5000) == 55000);
		TEST_ASSERT(Restore(saved, RemainingV1 | 60000, 9000000) == 9050000);
		TEST_ASSERT(Restore(3660000, 60000, 5000) == 65000);
		TEST_ASSERT(Restore(90000, RemainingV1 | 60000, 0) == 60000);
		TEST_ASSERT(Restore(0, RemainingV1 | 60000, 1000) == 0);
		TEST_ASSERT(Remaining(1000, 60000, 1000) == 0);
	}
};
