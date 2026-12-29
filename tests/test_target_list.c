#include "unity.h"

#include "engine_mechanics/target_list.h"

void setUp(void) {}
void tearDown(void) {}

static void test_add_writes_first_entries(void)
{
    struct SelectTarget entries[4];
    s32 count;

    entries[0].next = &entries[1];
    entries[0].prev = &entries[3];
    count = EngineTargetListAdd(entries, 0, 4, 1, 2, 10, 0);
    TEST_ASSERT_EQUAL_INT(1, count);
    TEST_ASSERT_EQUAL_INT(1, entries[0].x);
    TEST_ASSERT_EQUAL_INT(2, entries[0].y);
    TEST_ASSERT_EQUAL_INT(10, entries[0].uid);
    count = EngineTargetListAdd(entries, count, 4, 3, 4, 11, 5);
    TEST_ASSERT_EQUAL_INT(2, count);
    TEST_ASSERT_EQUAL_INT(11, entries[1].uid);
    TEST_ASSERT_EQUAL_INT(5, entries[1].extra);
    TEST_ASSERT_EQUAL_PTR(&entries[1], entries[0].next);
    TEST_ASSERT_EQUAL_PTR(&entries[3], entries[0].prev);
}

static void test_add_caps_at_capacity_without_overwrite(void)
{
    struct SelectTarget entries[68];
    s32 count;
    s32 i;

    for (i = 0; i < 68; i++)
    {
        entries[i].x = -99;
        entries[i].y = -99;
        entries[i].uid = -99;
        entries[i].extra = -99;
    }

    count = 0;
    for (i = 0; i < 65; i++)
        count = EngineTargetListAdd(entries, count, 64, (s8)(i % 30), (s8)(i / 30), (s8)(i + 1), 0);

    TEST_ASSERT_EQUAL_INT(64, count);
    for (i = 0; i < count; i++)
        TEST_ASSERT_EQUAL_INT(i + 1, entries[i].uid);
    TEST_ASSERT_EQUAL_INT(-99, entries[64].uid);
    TEST_ASSERT_EQUAL_INT(-99, entries[67].uid);
}

static void test_add_rejects_bad_inputs(void)
{
    struct SelectTarget entries[2];

    TEST_ASSERT_EQUAL_INT(0, EngineTargetListAdd(NULL, 0, 2, 1, 1, 1, 0));
    TEST_ASSERT_EQUAL_INT(0, EngineTargetListAdd(entries, 0, 0, 1, 1, 1, 0));
    TEST_ASSERT_EQUAL_INT(1, EngineTargetListAdd(entries, 1, 1, 1, 1, 1, 0));
    TEST_ASSERT_EQUAL_INT(-1, EngineTargetListAdd(entries, -1, 2, 1, 1, 1, 0));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_add_writes_first_entries);
    RUN_TEST(test_add_caps_at_capacity_without_overwrite);
    RUN_TEST(test_add_rejects_bad_inputs);
    return UNITY_END();
}
