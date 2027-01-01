#include "unity.h"
#include <string.h>
#include "constants/characters.h"

#define PASS_TEST_HACK
#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

void setUp(void)
{
    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
}

void tearDown(void)
{
}

static void test_live_class_holders_can_cross_hostile_occupants(void)
{
    TEST_ASSERT_EQUAL_INT(54, SKILL_PASS);
    TEST_ASSERT_TRUE(SkillUnitHasPass(&sUnits[2]));
    SetupUnit(130, CHARACTER_SETH, CLASS_EIRIKA_LORD, 6, 5, 16, 16, 0);
    TEST_ASSERT_TRUE(SkillUnitHasPass(&sUnits[130]));
    sClassData[2].number = CLASS_PALADIN;
    TEST_ASSERT_FALSE(SkillUnitHasPass(&sUnits[2]));
}

static void test_selection_can_temporarily_hide_the_mover(void)
{
    sUnits[2].state = US_HIDDEN;
    TEST_ASSERT_FALSE(SkillUnitHasPass(&sUnits[2]));
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    TEST_ASSERT_TRUE(SkillUnitHasPass(gActiveUnit));
    gActiveUnit->state |= US_RESCUED;
    TEST_ASSERT_FALSE(SkillUnitHasPass(gActiveUnit));
}

static void test_invalid_movers_and_scenes_fail_closed(void)
{
    struct Unit copy = sUnits[2];
    TEST_ASSERT_FALSE(SkillUnitHasPass(NULL));
    TEST_ASSERT_FALSE(SkillUnitHasPass(&copy));
    sUnits[2].xPos = -1;
    TEST_ASSERT_FALSE(SkillUnitHasPass(&sUnits[2]));
    sUnits[2].xPos = 0;
    TEST_ASSERT_TRUE(SkillUnitHasPass(&sUnits[2]));
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    TEST_ASSERT_FALSE(SkillUnitHasPass(&sUnits[2]));
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    TEST_ASSERT_FALSE(SkillUnitHasPass(&sUnits[2]));
    gBmSt.gameStateBits = 0;
    sUnits[2].curHP = 0;
    TEST_ASSERT_FALSE(SkillUnitHasPass(&sUnits[2]));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_live_class_holders_can_cross_hostile_occupants);
    RUN_TEST(test_selection_can_temporarily_hide_the_mover);
    RUN_TEST(test_invalid_movers_and_scenes_fail_closed);
    return UNITY_END();
}
