#include "unity.h"
#include <string.h>
#include "constants/characters.h"

#define RUN_THROUGH_TEST_HACK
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
    SetupUnit(130, CHARACTER_ONEILL, CLASS_ARMOR_KNIGHT, 5, 5, 16, 16, 0);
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

static s8 CanRunThrough(int id)
{
    return SkillMoveDestination(gActiveUnit, GetUnit(id), SKILL_EFFECT_RUN_THROUGH, sTerrain, &sDest);
}

static void test_choose_a_foe_only_with_a_legal_landing_space(void)
{
    TEST_ASSERT_EQUAL_INT(58, SKILL_RUN_THROUGH);
    TEST_ASSERT_TRUE(CanRunThrough(130));
    TEST_ASSERT_EQUAL_INT(6, sDest.x);
    TEST_ASSERT_EQUAL_INT(5, sDest.y);
    gBmMapUnit[5][6] = 1;
    TEST_ASSERT_FALSE(CanRunThrough(130));
    gBmMapUnit[5][6] = 0;
    sCosts[TERRAIN_PLAINS] = -1;
    TEST_ASSERT_FALSE(CanRunThrough(130));
}

static void test_ignore_allies_and_non_adjacent_foes(void)
{
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 16, 16, 0);
    SetupUnit(131, CHARACTER_ONEILL, CLASS_ARMOR_KNIGHT, 5, 4, 16, 16, 0);
    TEST_ASSERT_FALSE(CanRunThrough(1));
    TEST_ASSERT_FALSE(CanRunThrough(131));
    sUnits[130].state = US_BIT9;
    TEST_ASSERT_FALSE(CanRunThrough(130));
    sUnits[130].state = 0;
    sClassData[2].number = CLASS_PALADIN;
    TEST_ASSERT_FALSE(CanRunThrough(130));
}

static void test_recheck_occupancy_and_survival_after_combat(void)
{
    TEST_ASSERT_TRUE(CanRunThrough(130));
    sUnits[130].curHP = 0;
    TEST_ASSERT_TRUE(SkillRunThroughCanFinish(gActiveUnit, sTerrain, 6, 5));
    TEST_ASSERT_FALSE(SkillRunThroughCanFinish(gActiveUnit, sTerrain, 6, 4));
    TEST_ASSERT_FALSE(SkillRunThroughCanFinish(gActiveUnit, sTerrain, -1, 5));
    gBmMapUnit[5][6] = 130;
    TEST_ASSERT_FALSE(SkillRunThroughCanFinish(gActiveUnit, sTerrain, 6, 5));
    gBmMapUnit[5][6] = 0;
    sUnits[2].curHP = 0;
    TEST_ASSERT_FALSE(SkillRunThroughCanFinish(gActiveUnit, sTerrain, 6, 5));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_choose_a_foe_only_with_a_legal_landing_space);
    RUN_TEST(test_ignore_allies_and_non_adjacent_foes);
    RUN_TEST(test_recheck_occupancy_and_survival_after_combat);
    return UNITY_END();
}
