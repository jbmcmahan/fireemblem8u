#include "unity.h"
#include "engine_mechanics/engage_meter.h"

void setUp(void)
{
    EngageMeterReset();
}

void tearDown(void)
{
}

static void test_meter_activation_lasts_three_turns_and_recharges_once_per_fight(void)
{
    int capacity, i;

    for (capacity = 7; capacity <= 8; capacity++)
    {
        TEST_ASSERT_EQUAL_INT(capacity, EngageMeterCharge(1, capacity));
        TEST_ASSERT_TRUE(EngageMeterSpend(1, capacity));
        for (i = 3; i > 0; i--)
        {
            EngageMeterAdvance(1, capacity);
            TEST_ASSERT_EQUAL_INT(i, EngageMeterTurns(1));
            TEST_ASSERT_EQUAL_INT(0, EngageMeterCharge(1, capacity));
            TEST_ASSERT_FALSE(EngageMeterSpend(1, capacity));
            EngageMeterTick(1, capacity);
        }

        for (i = 0; i < capacity; i++)
        {
            EngageMeterTick(1, capacity);
            TEST_ASSERT_EQUAL_INT(0, EngageMeterTurns(1));
            TEST_ASSERT_EQUAL_INT(i, EngageMeterCharge(1, capacity));
            TEST_ASSERT_FALSE(EngageMeterSpend(1, capacity));
            EngageMeterAdvance(1, capacity);
        }
        EngageMeterAdvance(1, capacity);
        TEST_ASSERT_EQUAL_INT(capacity, EngageMeterCharge(1, capacity));
    }
}

static void test_meter_slot_bounds_and_faction_changes(void)
{
    int i;

    for (i = 0; i < 256; i++)
    {
        if (i > 0 && i <= 62)
            continue;

        TEST_ASSERT_FALSE(EngageMeterSpend(i, 8));
        EngageMeterAdvance(i, 8);
        EngageMeterTick(i, 8);
        EngageMeterForget(i);
        TEST_ASSERT_EQUAL_INT(0, EngageMeterCharge(i, 8));
        TEST_ASSERT_EQUAL_INT(0, EngageMeterTurns(i));
    }

    TEST_ASSERT_FALSE(EngageMeterSpend(62, 0));
    TEST_ASSERT_FALSE(EngageMeterSpend(62, 9));
    TEST_ASSERT_TRUE(EngageMeterSpend(62, 8));
    EngageMeterMove(62, 1);
    TEST_ASSERT_EQUAL_INT(0, EngageMeterTurns(62));
    TEST_ASSERT_EQUAL_INT(3, EngageMeterTurns(1));
    EngageMeterMove(1, 0x81);
    TEST_ASSERT_EQUAL_INT(0, EngageMeterTurns(0x81));
    TEST_ASSERT_EQUAL_INT(8, EngageMeterCharge(1, 8));
    TEST_ASSERT_TRUE(EngageMeterSpend(1, 8));
    EngageMeterMove(0x81, 1);
    TEST_ASSERT_EQUAL_INT(8, EngageMeterCharge(1, 8));
    TEST_ASSERT_TRUE(EngageMeterSpend(1, 8));
    EngageMeterForget(1);
    TEST_ASSERT_EQUAL_INT(8, EngageMeterCharge(1, 8));
}

static void test_meter_suspend_round_trip_covers_each_saved_blue_slot(void)
{
    struct EngageMeterSuspend save;
    int i;

    TEST_ASSERT_EQUAL_INT(40, sizeof(save));
    for (i = 1; i <= 62; i++)
        gEngageMeter[i] = i % 12;
    EngageMeterPack(&save, 123, 456);
    TEST_ASSERT_EQUAL_INT(0x21, save.steps[0]);
    TEST_ASSERT_EQUAL_INT(3, save.steps[25]);

    EngageMeterReset();
    EngageMeterUnpack(&save, 123, 456);
    for (i = 1; i <= 62; i++)
        TEST_ASSERT_EQUAL_INT(i <= 51 ? i % 12 : 0, gEngageMeter[i]);
}

static void test_meter_missing_stale_and_corrupt_records_start_full(void)
{
    struct EngageMeterSuspend save;

    TEST_ASSERT_TRUE(EngageMeterSpend(2, 7));
    EngageMeterPack(&save, 10, 20);
    EngageMeterUnpack(NULL, 10, 20);
    TEST_ASSERT_EQUAL_INT(7, EngageMeterCharge(2, 7));

    EngageMeterUnpack(&save, 11, 20);
    TEST_ASSERT_EQUAL_INT(7, EngageMeterCharge(2, 7));
    EngageMeterUnpack(&save, 10, 21);
    TEST_ASSERT_EQUAL_INT(7, EngageMeterCharge(2, 7));
    EngageMeterUnpack(&save, 10, 20);
    TEST_ASSERT_EQUAL_INT(3, EngageMeterTurns(2));

    save.steps[1] ^= 1;
    EngageMeterUnpack(&save, 10, 20);
    TEST_ASSERT_EQUAL_INT(7, EngageMeterCharge(2, 7));
    save.steps[1] ^= 1;
    save.tag = 0;
    EngageMeterUnpack(&save, 10, 20);
    TEST_ASSERT_EQUAL_INT(7, EngageMeterCharge(2, 7));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_meter_activation_lasts_three_turns_and_recharges_once_per_fight);
    RUN_TEST(test_meter_slot_bounds_and_faction_changes);
    RUN_TEST(test_meter_suspend_round_trip_covers_each_saved_blue_slot);
    RUN_TEST(test_meter_missing_stale_and_corrupt_records_start_full);
    return UNITY_END();
}
