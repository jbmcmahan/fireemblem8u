#define SPECIAL_DANCE_TEST_HACK

#include "unity.h"
#include "constants/characters.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

void setUp(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_DANCER, 4, 4, 10, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 24, 30, US_UNSELECTABLE);
    sClassData[1].attributes |= CA_DANCE;
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
}

void tearDown(void)
{
}

static void test_dance_sets_one_nonstacking_bonus_and_keeps_ai_bits(void)
{
    struct Unit * target = &sUnits[2];

    TEST_ASSERT_EQUAL_INT(64, SKILL_SPECIAL_DANCE);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());

    target->aiFlags = 0x7F;
    TEST_ASSERT_EQUAL_INT(0, SkillSpecialDanceBonus(target));
    SkillApplySpecialDance(gActiveUnit, target);
    TEST_ASSERT_EQUAL_INT(3, SkillSpecialDanceBonus(target));
    TEST_ASSERT_EQUAL_INT(0xFF, target->aiFlags);
    TEST_ASSERT_EQUAL_INT(0, SkillSpecialDanceBonus(gActiveUnit));
    SkillApplySpecialDance(gActiveUnit, target);
    TEST_ASSERT_EQUAL_INT(3, SkillSpecialDanceBonus(target));
    TEST_ASSERT_EQUAL_INT(0xFF, target->aiFlags);
    TEST_ASSERT_EQUAL_INT(US_UNSELECTABLE, target->state);
    TEST_ASSERT_EQUAL_INT(24, target->curHP);
    target->aiFlags &= ~UNIT_SPECIAL_DANCE;
    TEST_ASSERT_EQUAL_INT(0, SkillSpecialDanceBonus(target));
    TEST_ASSERT_EQUAL_INT(0x7F, target->aiFlags);
}

static void test_only_actual_dancers_granted_the_skill_apply_it(void)
{
    sClassData[1].attributes &= ~CA_DANCE;
    SkillApplySpecialDance(gActiveUnit, &sUnits[2]);
    TEST_ASSERT_EQUAL_INT(0, SkillSpecialDanceBonus(&sUnits[2]));
    sClassData[1].attributes |= CA_DANCE;
    sClassData[1].number = CLASS_BARD;
    SkillApplySpecialDance(gActiveUnit, &sUnits[2]);
    TEST_ASSERT_EQUAL_INT(0, SkillSpecialDanceBonus(&sUnits[2]));
}

static void test_only_valid_adjacent_allies_can_be_refreshed(void)
{
    struct Unit * target = &sUnits[2];

    SkillApplySpecialDance(NULL, target);
    SkillApplySpecialDance(gActiveUnit, NULL);
    target->state = 0;
    SkillApplySpecialDance(gActiveUnit, target);
    TEST_ASSERT_EQUAL_INT(0, SkillSpecialDanceBonus(target));
    target->state = US_UNSELECTABLE | US_RESCUED;
    SkillApplySpecialDance(gActiveUnit, target);
    TEST_ASSERT_EQUAL_INT(0, target->aiFlags);
    target->state = US_UNSELECTABLE;
    gBmMapUnit[5][4] = 0;
    gBmMapUnit[6][4] = 2;
    target->yPos = 6;
    SkillApplySpecialDance(gActiveUnit, target);
    TEST_ASSERT_EQUAL_INT(0, SkillSpecialDanceBonus(target));
    SetupUnit(0x81, CHARACTER_FRANZ, CLASS_CAVALIER, 4, 5, 8, 30, US_UNSELECTABLE);
    SkillApplySpecialDance(gActiveUnit, &sUnits[0x81]);
    TEST_ASSERT_EQUAL_INT(0, SkillSpecialDanceBonus(&sUnits[0x81]));
    SkillApplySpecialDance(gActiveUnit, target);
    TEST_ASSERT_EQUAL_INT(0, target->aiFlags);
}

static void test_hidden_moving_dancer_and_map_only_effect(void)
{
    gActiveUnit->state = US_HIDDEN;
    gBmMapUnit[4][4] = 0;
    SkillApplySpecialDance(gActiveUnit, &sUnits[2]);
    TEST_ASSERT_EQUAL_INT(3, SkillSpecialDanceBonus(&sUnits[2]));
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    TEST_ASSERT_EQUAL_INT(0, SkillSpecialDanceBonus(&sUnits[2]));
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    TEST_ASSERT_EQUAL_INT(0, SkillSpecialDanceBonus(&sUnits[2]));
    gBmSt.gameStateBits = 0;
    sUnits[2].curHP = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillSpecialDanceBonus(&sUnits[2]));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_dance_sets_one_nonstacking_bonus_and_keeps_ai_bits);
    RUN_TEST(test_only_actual_dancers_granted_the_skill_apply_it);
    RUN_TEST(test_only_valid_adjacent_allies_can_be_refreshed);
    RUN_TEST(test_hidden_moving_dancer_and_map_only_effect);
    return UNITY_END();
}
