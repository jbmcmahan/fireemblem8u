#include "unity.h"
#include <string.h>
#include "constants/characters.h"

#define SWAP_TEST_HACK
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
    sClassData[1].pMovCostTable[0] = sCosts;
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
}

void tearDown(void)
{
}

static s8 CanSwap(int id)
{
    return SkillMoveDestination(gActiveUnit, GetUnit(id), SKILL_EFFECT_SWAP, sTerrain, &sDest);
}

static void test_swap_checks_both_tiles_without_moving_either_unit(void)
{
    TEST_ASSERT_EQUAL_INT(66, SKILL_SWAP);
    TEST_ASSERT_TRUE(CanSwap(1));
    TEST_ASSERT_EQUAL_INT(5, sDest.x);
    TEST_ASSERT_EQUAL_INT(5, sDest.y);
    SetupUnit(3, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 16, 16, 0);
    sClassData[3].pMovCostTable[0] = sCosts;
    TEST_ASSERT_TRUE(CanSwap(3));
    TEST_ASSERT_EQUAL_INT(4, sDest.x);
    TEST_ASSERT_EQUAL_INT(4, sDest.y);
    TEST_ASSERT_EQUAL_INT(5, sUnits[2].yPos);
}

static void test_swap_rejects_illegal_destinations(void)
{
    s8 allyCosts[TERRAIN_COUNT];
    memset(allyCosts, 1, sizeof(allyCosts));
    sClassData[1].pMovCostTable[0] = allyCosts;
    sCosts[TERRAIN_PLAINS] = -1;
    TEST_ASSERT_FALSE(CanSwap(1));
    sCosts[TERRAIN_PLAINS] = 1;
    allyCosts[TERRAIN_PLAINS] = -1;
    TEST_ASSERT_FALSE(CanSwap(1));
    allyCosts[TERRAIN_PLAINS] = 1;
    TEST_ASSERT_TRUE(CanSwap(1));
    sUnits[1].state = US_IN_BALLISTA;
    TEST_ASSERT_FALSE(CanSwap(1));
    sUnits[1].state = 0;
    gBmMapUnit[5][4] = 3;
    TEST_ASSERT_FALSE(CanSwap(1));
    gBmMapUnit[5][4] = 0;
    gBmMapHidden[5][4] = HIDDEN_BIT_UNIT;
    TEST_ASSERT_FALSE(CanSwap(1));
}

static void test_swap_requires_a_same_faction_live_neighbor_and_an_available_user(void)
{
    SetupUnit(130, CHARACTER_ONEILL, CLASS_ARMOR_KNIGHT, 4, 4, 16, 16, 0);
    SetupUnit(3, CHARACTER_SETH, CLASS_PALADIN, 5, 4, 16, 16, 0);
    TEST_ASSERT_FALSE(CanSwap(130));
    TEST_ASSERT_FALSE(CanSwap(3));
    TEST_ASSERT_FALSE(CanSwap(2));
    TEST_ASSERT_FALSE(CanSwap(0));
    sUnits[1].state = US_RESCUED;
    TEST_ASSERT_FALSE(CanSwap(1));
    sUnits[1].state = 0;
    gActiveUnit->state = US_CANTOING;
    TEST_ASSERT_FALSE(CanSwap(1));
    gActiveUnit->state = US_IN_BALLISTA;
    TEST_ASSERT_FALSE(CanSwap(1));
    gActiveUnit->state = 0;
    sClassData[2].number = CLASS_PALADIN;
    TEST_ASSERT_FALSE(CanSwap(1));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_swap_checks_both_tiles_without_moving_either_unit);
    RUN_TEST(test_swap_rejects_illegal_destinations);
    RUN_TEST(test_swap_requires_a_same_faction_live_neighbor_and_an_available_user);
    return UNITY_END();
}
