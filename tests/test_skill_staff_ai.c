#include "unity.h"
#include <string.h>

#include "engine_mechanics/skill_staff_ai.h"

void setUp(void) {}
void tearDown(void) {}

#define MAP_W 15
#define MAP_H 15

static u8 sMovementRows[MAP_H][MAP_W];
static u8 * sMovementPtrs[MAP_H];
static u8 sUnitRows[MAP_H][MAP_W];
static u8 * sUnitPtrs[MAP_H];
static s32 sScores[MAP_H][MAP_W];

static s32 ScoreAt(s32 x, s32 y, void * context)
{
    (void)context;
    return sScores[y][x];
}

static void ResetMaps(void)
{
    s32 i;
    memset(sMovementRows, 0xFF, sizeof(sMovementRows));
    memset(sUnitRows, 0, sizeof(sUnitRows));
    memset(sScores, 0, sizeof(sScores));
    for (i = 0; i < MAP_H; i++)
    {
        sMovementPtrs[i] = sMovementRows[i];
        sUnitPtrs[i] = sUnitRows[i];
    }
}

static s8 FindBest(s32 tx, s32 ty, s32 maxRange, s32 * outX, s32 * outY)
{
    return SkillStaffAiFindBestOrigin(
        tx, ty, maxRange, (const u8 * const *)sMovementPtrs,
        (const u8 * const *)sUnitPtrs, 1, MAP_W, MAP_H, 120,
        ScoreAt, NULL, outX, outY);
}

static void test_stationary_distance_two_origin_is_legal(void)
{
    s32 x;
    s32 y;

    ResetMaps();
    sMovementRows[3][3] = 0;
    sMovementRows[3][4] = 120;
    sMovementRows[3][5] = 255;
    sMovementRows[2][3] = 120;
    sMovementRows[4][3] = 120;
    sMovementRows[2][2] = 255;
    sUnitRows[3][3] = 1;
    sScores[3][3] = 10;

    TEST_ASSERT_EQUAL_INT(1, FindBest(5, 3, 2, &x, &y));
    TEST_ASSERT_EQUAL_INT(3, x);
    TEST_ASSERT_EQUAL_INT(3, y);
}

static void test_stationary_distance_two_requires_extended_range(void)
{
    s32 x;
    s32 y;

    ResetMaps();
    sMovementRows[3][3] = 0;
    sMovementRows[3][4] = 120;
    sMovementRows[3][5] = 255;
    sUnitRows[3][3] = 1;
    sScores[3][3] = 10;

    TEST_ASSERT_EQUAL_INT(0, FindBest(5, 3, 1, &x, &y));
    TEST_ASSERT_EQUAL_INT(1, FindBest(5, 3, 2, &x, &y));
    TEST_ASSERT_EQUAL_INT(3, x);
    TEST_ASSERT_EQUAL_INT(3, y);
}

static void test_diagonal_distance_two_origin(void)
{
    s32 x;
    s32 y;

    ResetMaps();
    sMovementRows[3][3] = 0;
    sMovementRows[2][3] = 120;
    sMovementRows[3][2] = 120;
    sMovementRows[2][2] = 255;
    sUnitRows[3][3] = 1;
    sScores[3][3] = 5;

    TEST_ASSERT_EQUAL_INT(1, FindBest(2, 2, 2, &x, &y));
    TEST_ASSERT_EQUAL_INT(3, x);
    TEST_ASSERT_EQUAL_INT(3, y);
}

static void test_adjacent_origin_preferred_on_tie(void)
{
    s32 x;
    s32 y;

    ResetMaps();
    sMovementRows[3][3] = 0;
    sMovementRows[3][4] = 2;
    sUnitRows[3][3] = 1;
    sScores[3][3] = 10;
    sScores[3][4] = 10;

    TEST_ASSERT_EQUAL_INT(1, FindBest(5, 3, 2, &x, &y));
    TEST_ASSERT_EQUAL_INT(4, x);
    TEST_ASSERT_EQUAL_INT(3, y);
}

static void test_safer_distance_two_origin_wins_over_adjacent(void)
{
    s32 x;
    s32 y;

    ResetMaps();
    sMovementRows[3][3] = 0;
    sMovementRows[3][4] = 2;
    sUnitRows[3][3] = 1;
    sScores[3][3] = 30;
    sScores[3][4] = 10;

    TEST_ASSERT_EQUAL_INT(1, FindBest(5, 3, 2, &x, &y));
    TEST_ASSERT_EQUAL_INT(3, x);
    TEST_ASSERT_EQUAL_INT(3, y);
}

static void test_blocked_and_occupied_origins_are_skipped(void)
{
    s32 x;
    s32 y;

    ResetMaps();
    sMovementRows[3][3] = 0;
    sMovementRows[3][4] = 120;
    sMovementRows[2][3] = 120;
    sMovementRows[4][3] = 120;
    sMovementRows[2][2] = 255;
    sUnitRows[3][3] = 1;
    sUnitRows[3][4] = 2;

    TEST_ASSERT_EQUAL_INT(1, FindBest(4, 3, 1, &x, &y));
    TEST_ASSERT_EQUAL_INT(3, x);
    TEST_ASSERT_EQUAL_INT(3, y);

    ResetMaps();
    sMovementRows[3][4] = 2;
    sUnitRows[3][4] = 2;
    TEST_ASSERT_EQUAL_INT(0, FindBest(4, 3, 1, &x, &y));
}

static void test_map_edge_and_distance_three(void)
{
    s32 x;
    s32 y;

    ResetMaps();
    sMovementRows[0][0] = 0;
    sUnitRows[0][0] = 1;
    sScores[0][0] = 1;

    TEST_ASSERT_EQUAL_INT(1, FindBest(0, 3, 3, &x, &y));
    TEST_ASSERT_EQUAL_INT(0, x);
    TEST_ASSERT_EQUAL_INT(0, y);
    TEST_ASSERT_EQUAL_INT(0, FindBest(0, 3, 2, &x, &y));
}

static void test_moving_caster_target_beyond_movement(void)
{
    s32 x;
    s32 y;

    ResetMaps();
    sMovementRows[3][3] = 0;
    sMovementRows[4][3] = 1;
    sMovementRows[5][3] = 2;
    sMovementRows[6][3] = 3;
    sMovementRows[7][3] = 4;
    sUnitRows[3][3] = 1;
    sScores[3][3] = 1;
    sScores[5][3] = 5;

    TEST_ASSERT_EQUAL_INT(1, FindBest(3, 8, 3, &x, &y));
    TEST_ASSERT_EQUAL_INT(3, x);
    TEST_ASSERT_EQUAL_INT(5, y);
}

static void test_invalid_inputs_are_inert(void)
{
    s32 x;
    s32 y;

    ResetMaps();
    sMovementRows[3][3] = 0;
    sUnitRows[3][3] = 1;

    TEST_ASSERT_EQUAL_INT(0, FindBest(3, 3, 0, &x, &y));
    TEST_ASSERT_EQUAL_INT(0, FindBest(-1, 3, 2, &x, &y));
    TEST_ASSERT_EQUAL_INT(0, FindBest(3, 15, 2, &x, &y));
    TEST_ASSERT_EQUAL_INT(0, SkillStaffAiFindBestOrigin(3, 3, 1, NULL, (const u8 * const *)sUnitPtrs, 1, MAP_W, MAP_H, 120, ScoreAt, NULL, &x, &y));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_stationary_distance_two_origin_is_legal);
    RUN_TEST(test_stationary_distance_two_requires_extended_range);
    RUN_TEST(test_diagonal_distance_two_origin);
    RUN_TEST(test_adjacent_origin_preferred_on_tie);
    RUN_TEST(test_safer_distance_two_origin_wins_over_adjacent);
    RUN_TEST(test_blocked_and_occupied_origins_are_skipped);
    RUN_TEST(test_map_edge_and_distance_three);
    RUN_TEST(test_moving_caster_target_beyond_movement);
    RUN_TEST(test_invalid_inputs_are_inert);
    return UNITY_END();
}
