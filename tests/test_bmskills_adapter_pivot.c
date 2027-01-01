#include "unity.h"
#include <string.h>
#include "constants/characters.h"

#define PIVOT_TEST_HACK
#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static s8 sCosts[TERRAIN_COUNT];
static u8 sPlains[MAP_W];
static u8 * sTerrain[MAP_H];
static struct Vec2 sDest;

void setUp(void)
{
    int i;
    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, US_HIDDEN);
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 16, 16, US_UNSELECTABLE);
    memset(sCosts, 1, sizeof(sCosts));
    memset(sPlains, TERRAIN_PLAINS, sizeof(sPlains));
    for (i = 0; i < MAP_H; i++)
        sTerrain[i] = sPlains;
    sClassData[2].pMovCostTable[0] = sCosts;
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
}

void tearDown(void)
{
}

static s8 CanPivot(int id)
{
    return SkillMoveDestination(gActiveUnit, GetUnit(id), SKILL_EFFECT_PIVOT, sTerrain, &sDest);
}

static void test_pivot_lands_on_far_side_of_adjacent_ally(void)
{
    TEST_ASSERT_EQUAL_INT(56, SKILL_PIVOT);
    TEST_ASSERT_TRUE(CanPivot(1));
    TEST_ASSERT_EQUAL_INT(6, sDest.x);
    TEST_ASSERT_EQUAL_INT(5, sDest.y);
    SetupUnit(3, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 16, 16, 0);
    TEST_ASSERT_TRUE(CanPivot(3));
    TEST_ASSERT_EQUAL_INT(4, sDest.x);
    TEST_ASSERT_EQUAL_INT(3, sDest.y);
    TEST_ASSERT_EQUAL_INT(5, sUnits[2].yPos);
}

static void test_pivot_rejects_illegal_destinations(void)
{
    sCosts[TERRAIN_PLAINS] = -1;
    TEST_ASSERT_FALSE(CanPivot(1));
    sCosts[TERRAIN_PLAINS] = 1;
    gBmMapUnit[5][6] = 132;
    TEST_ASSERT_FALSE(CanPivot(1));
    gBmMapUnit[5][6] = 0;
    gBmMapHidden[5][6] = HIDDEN_BIT_UNIT;
    TEST_ASSERT_FALSE(CanPivot(1));
    gBmMapSize.x = 6;
    TEST_ASSERT_FALSE(CanPivot(1));
}

static void test_pivot_requires_a_same_faction_live_neighbor_and_an_available_user(void)
{
    SetupUnit(130, CHARACTER_ONEILL, CLASS_ARMOR_KNIGHT, 4, 4, 16, 16, 0);
    SetupUnit(3, CHARACTER_SETH, CLASS_PALADIN, 5, 4, 16, 16, 0);
    TEST_ASSERT_FALSE(CanPivot(130));
    TEST_ASSERT_FALSE(CanPivot(3));
    TEST_ASSERT_FALSE(CanPivot(2));
    TEST_ASSERT_FALSE(CanPivot(0));
    sUnits[1].state = US_RESCUED;
    TEST_ASSERT_FALSE(CanPivot(1));
    sUnits[1].state = 0;
    gActiveUnit->state = US_CANTOING;
    TEST_ASSERT_FALSE(CanPivot(1));
    gActiveUnit->state = US_IN_BALLISTA;
    TEST_ASSERT_FALSE(CanPivot(1));
    gActiveUnit->state = 0;
    sClassData[2].number = CLASS_PALADIN;
    TEST_ASSERT_FALSE(CanPivot(1));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_pivot_lands_on_far_side_of_adjacent_ally);
    RUN_TEST(test_pivot_rejects_illegal_destinations);
    RUN_TEST(test_pivot_requires_a_same_faction_live_neighbor_and_an_available_user);
    return UNITY_END();
}
