#include "unity.h"

#include "engine_mechanics/skill_staff_range.h"

void setUp(void) {}
void tearDown(void) {}

static void test_add_interval_unions_overlapping_ranges(void)
{
    struct SkillStaffRangeInterval intervals[4];
    s32 count;

    count = SkillStaffRangeAddInterval(intervals, 0, 4, 1, 2);
    TEST_ASSERT_EQUAL_INT(1, count);
    count = SkillStaffRangeAddInterval(intervals, count, 4, 1, 2);
    TEST_ASSERT_EQUAL_INT(1, count);
    count = SkillStaffRangeAddInterval(intervals, count, 4, 1, 6);
    TEST_ASSERT_EQUAL_INT(1, count);
    count = SkillStaffRangeAddInterval(intervals, count, 4, 1, 5);
    TEST_ASSERT_EQUAL_INT(1, count);
    TEST_ASSERT_EQUAL_INT(1, intervals[0].minRange);
    TEST_ASSERT_EQUAL_INT(6, intervals[0].maxRange);
}

static void test_add_interval_caps_and_rejects_inverted(void)
{
    struct SkillStaffRangeInterval intervals[2];
    s32 count;

    intervals[1].minRange = 99;
    intervals[1].maxRange = 99;
    count = SkillStaffRangeAddInterval(intervals, 0, 1, 2, 1);
    TEST_ASSERT_EQUAL_INT(0, count);
    count = SkillStaffRangeAddInterval(intervals, 0, 1, 1, 2);
    TEST_ASSERT_EQUAL_INT(1, count);
    count = SkillStaffRangeAddInterval(intervals, count, 1, 1, 3);
    TEST_ASSERT_EQUAL_INT(1, count);
    TEST_ASSERT_EQUAL_INT(3, intervals[0].maxRange);
    count = SkillStaffRangeAddInterval(intervals, count, 1, 5, 7);
    TEST_ASSERT_EQUAL_INT(1, count);
    TEST_ASSERT_EQUAL_INT(99, intervals[1].minRange);
}

static void test_overlapping_staff_ranges_are_order_independent(void)
{
    struct SkillStaffRangeInterval ranges[3];
    s32 n;

    n = SkillStaffRangeAddInterval(ranges, 0, 3, 1, 14);
    n = SkillStaffRangeAddInterval(ranges, n, 3, 1, 13);
    n = SkillStaffRangeAddInterval(ranges, n, 3, 1, 2);
    TEST_ASSERT_EQUAL_INT(1, n);
    TEST_ASSERT_EQUAL_INT(1, ranges[0].minRange);
    TEST_ASSERT_EQUAL_INT(14, ranges[0].maxRange);

    n = SkillStaffRangeAddInterval(ranges, 0, 3, 1, 2);
    n = SkillStaffRangeAddInterval(ranges, n, 3, 4, 6);
    TEST_ASSERT_EQUAL_INT(2, n);
    n = SkillStaffRangeAddInterval(ranges, n, 3, 2, 5);
    TEST_ASSERT_EQUAL_INT(1, n);
    TEST_ASSERT_EQUAL_INT(1, ranges[0].minRange);
    TEST_ASSERT_EQUAL_INT(6, ranges[0].maxRange);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_add_interval_unions_overlapping_ranges);
    RUN_TEST(test_add_interval_caps_and_rejects_inverted);
    RUN_TEST(test_overlapping_staff_ranges_are_order_independent);
    return UNITY_END();
}
