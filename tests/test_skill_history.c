#include "unity.h"
#include "engine_mechanics/skill_history.h"

void setUp(void)
{
    SkillHistoryReset();
}

void tearDown(void) {}

static void test_each_combatant_remembers_its_own_last_opponent(void)
{
    TEST_ASSERT_FALSE(SkillHistoryMatches(2, 0x82));
    SkillHistoryRecord(2, 0x82);
    TEST_ASSERT_TRUE(SkillHistoryMatches(2, 0x82));
    TEST_ASSERT_TRUE(SkillHistoryMatches(0x82, 2));
    SkillHistoryRecord(0x82, 3);
    TEST_ASSERT_TRUE(SkillHistoryMatches(2, 0x82));
    TEST_ASSERT_FALSE(SkillHistoryMatches(0x82, 2));
    TEST_ASSERT_TRUE(SkillHistoryMatches(0x82, 3));
    SkillHistoryRecord(2, 0x83);
    TEST_ASSERT_FALSE(SkillHistoryMatches(2, 0x82));
    TEST_ASSERT_TRUE(SkillHistoryMatches(2, 0x83));
    TEST_ASSERT_TRUE(SkillHistoryMatches(0x82, 3));
}

static void test_retiring_a_slot_clears_all_references_to_it(void)
{
    SkillHistoryRecord(2, 0x82);
    SkillHistoryRecord(3, 0x82);
    SkillHistoryRecord(0x41, 0x83);
    SkillHistoryForget(0x82);
    TEST_ASSERT_FALSE(SkillHistoryMatches(2, 0x82));
    TEST_ASSERT_FALSE(SkillHistoryMatches(3, 0x82));
    TEST_ASSERT_FALSE(SkillHistoryMatches(0x82, 3));
    TEST_ASSERT_TRUE(SkillHistoryMatches(0x41, 0x83));
    SkillHistoryReset();
    TEST_ASSERT_FALSE(SkillHistoryMatches(0x83, 0x41));
    TEST_ASSERT_FALSE(SkillHistoryMatches(0x41, 0x83));
}

static void test_changing_faction_moves_inbound_and_outbound_history(void)
{
    SkillHistoryRecord(2, 0x82);
    SkillHistoryRecord(3, 0x82);
    SkillHistoryRecord(4, 0x83);
    SkillHistoryMove(0x82, 4);
    TEST_ASSERT_TRUE(SkillHistoryMatches(2, 4));
    TEST_ASSERT_TRUE(SkillHistoryMatches(3, 4));
    TEST_ASSERT_TRUE(SkillHistoryMatches(4, 3));
    TEST_ASSERT_FALSE(SkillHistoryMatches(0x83, 4));
    TEST_ASSERT_FALSE(SkillHistoryMatches(2, 0x82));
    TEST_ASSERT_FALSE(SkillHistoryMatches(0x82, 3));
}

static void test_invalid_or_identical_slots_never_change_history(void)
{
    SkillHistoryRecord(1, 0xB2);
    SkillHistoryRecord(0, 0xB2);
    SkillHistoryRecord(1, 0xFF);
    SkillHistoryRecord(1, 1);
    SkillHistoryMove(1, 1);
    SkillHistoryMove(0, 1);
    SkillHistoryMove(0xB2, 0xFF);
    TEST_ASSERT_FALSE(SkillHistoryMatches(1, 0));
    TEST_ASSERT_FALSE(SkillHistoryMatches(0xFF, 0));
    TEST_ASSERT_FALSE(SkillHistoryMatches(1, 1));
    TEST_ASSERT_TRUE(SkillHistoryMatches(1, 0xB2));
    TEST_ASSERT_TRUE(SkillHistoryMatches(0xB2, 1));
}

static s8 IsHolder(u8 holder, u8 opponent)
{
    return holder < 0x40 && opponent != 0x83;
}

static void test_suspend_keeps_only_valid_holder_history_and_rejects_older_data(void)
{
    struct SkillHistorySuspend save;

    TEST_ASSERT_EQUAL_UINT(0x1C, sizeof(save));
    SkillHistoryRecord(2, 0x82);
    SkillHistoryRecord(3, 0x82);
    SkillHistoryRecord(4, 0x83);
    SkillHistoryPack(&save, 100, 2, 0x82, IsHolder);
    SkillHistoryReset();
    SkillHistoryUnpack(&save, 100, IsHolder);
    TEST_ASSERT_TRUE(SkillHistoryMatches(2, 0x82));
    TEST_ASSERT_TRUE(SkillHistoryMatches(3, 0x82));
    TEST_ASSERT_FALSE(SkillHistoryMatches(0x82, 3));
    TEST_ASSERT_FALSE(SkillHistoryMatches(4, 0x83));
    SkillHistoryUnpack(&save, 101, IsHolder);
    TEST_ASSERT_FALSE(SkillHistoryMatches(2, 0x82));
    save.tag = 0;
    SkillHistoryUnpack(&save, 100, IsHolder);
    TEST_ASSERT_FALSE(SkillHistoryMatches(3, 0x82));
}

static void test_suspend_prioritizes_the_pending_action_without_overflow(void)
{
    struct
    {
        struct SkillHistorySuspend save;
        u32 guard;
    } buffer;
    int i;

    buffer.guard = 0xDEADBEEF;
    for (i = 1; i <= 12; i++)
        SkillHistoryRecord(i, 0x82);
    SkillHistoryPack(&buffer.save, 50, 12, 11, IsHolder);
    TEST_ASSERT_EQUAL_HEX32(0xDEADBEEF, buffer.guard);
    SkillHistoryUnpack(&buffer.save, 50, IsHolder);
    TEST_ASSERT_TRUE(SkillHistoryMatches(12, 0x82));
    TEST_ASSERT_TRUE(SkillHistoryMatches(11, 0x82));
    TEST_ASSERT_TRUE(SkillHistoryMatches(8, 0x82));
    TEST_ASSERT_FALSE(SkillHistoryMatches(9, 0x82));
    TEST_ASSERT_FALSE(SkillHistoryMatches(10, 0x82));
}

static void test_resume_rechecks_slots_and_a_later_empty_save_erases_the_record(void)
{
    struct SkillHistorySuspend save;
    struct SkillHistorySuspend empty = {0};

    SkillHistoryRecord(2, 0x82);
    SkillHistoryPack(&save, 50, 2, 2, IsHolder);
    TEST_ASSERT_EQUAL_UINT8(2, save.holders[0]);
    TEST_ASSERT_EQUAL_UINT8(0, save.holders[1]);
    save.opponents[0] = 0x83;
    SkillHistoryUnpack(&save, 50, IsHolder);
    TEST_ASSERT_FALSE(SkillHistoryMatches(2, 0x82));
    TEST_ASSERT_FALSE(SkillHistoryMatches(2, 0x83));

    SkillHistoryPack(&save, 51, 0, 0, IsHolder);
    TEST_ASSERT_EQUAL_MEMORY(&empty, &save, sizeof(save));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_each_combatant_remembers_its_own_last_opponent);
    RUN_TEST(test_retiring_a_slot_clears_all_references_to_it);
    RUN_TEST(test_changing_faction_moves_inbound_and_outbound_history);
    RUN_TEST(test_invalid_or_identical_slots_never_change_history);
    RUN_TEST(test_suspend_keeps_only_valid_holder_history_and_rejects_older_data);
    RUN_TEST(test_suspend_prioritizes_the_pending_action_without_overflow);
    RUN_TEST(test_resume_rechecks_slots_and_a_later_empty_save_erases_the_record);
    return UNITY_END();
}
