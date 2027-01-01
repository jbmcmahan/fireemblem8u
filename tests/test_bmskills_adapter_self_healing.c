#define SELF_HEALING_TEST_HACK

#include "unity.h"
#include "constants/characters.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

void setUp(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_EIRIKA_LORD, 4, 4, 10, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_PALADIN, 4, 5, 24, 30, 0);
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
}

void tearDown(void)
{
}

static void test_only_healing_staves_can_target_the_holder(void)
{
    int items[] = { ITEM_STAFF_HEAL, ITEM_STAFF_MEND, ITEM_STAFF_RECOVER, ITEM_STAFF_PHYSIC,
        ITEM_STAFF_FORTIFY, ITEM_STAFF_LATONA, ITEM_STAFF_RESTORE, ITEM_VULNERARY, ITEM_PACKED_MEAL,
        ITEM_ELIXIR, ITEM_STAFF_BARRIER, ITEM_STAFF_RESCUE, ITEM_STAFF_SLEEP };
    int i;

    TEST_ASSERT_EQUAL_INT(60, SKILL_SELF_HEALING);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());

    for (i = 0; i < (int)ARRAY_COUNT(items); i++)
    {
        TEST_ASSERT_EQUAL_INT(i < 6, SkillCanSelfHeal(&sUnits[1], (2 << 8) | items[i]));
        TEST_ASSERT_FALSE(SkillCanSelfHeal(&sUnits[2], items[i]));
    }
}

static void test_injury_and_deployment_boundaries(void)
{
    int flags[] = { US_DEAD, US_RESCUED, US_NOT_DEPLOYED, US_IN_BALLISTA, US_BIT16 };
    struct Unit copy = *gActiveUnit;
    int i;

    TEST_ASSERT_FALSE(SkillCanSelfHeal(NULL, ITEM_STAFF_HEAL));
    TEST_ASSERT_FALSE(SkillCanSelfHeal(&copy, ITEM_STAFF_HEAL));

    gActiveUnit->curHP = 30;
    TEST_ASSERT_FALSE(SkillCanSelfHeal(gActiveUnit, ITEM_STAFF_HEAL));
    gActiveUnit->curHP = 29;
    TEST_ASSERT_TRUE(SkillCanSelfHeal(gActiveUnit, ITEM_STAFF_HEAL));
    gActiveUnit->curHP = 0;
    TEST_ASSERT_FALSE(SkillCanSelfHeal(gActiveUnit, ITEM_STAFF_HEAL));
    gActiveUnit->curHP = 1;
    TEST_ASSERT_TRUE(SkillCanSelfHeal(gActiveUnit, ITEM_STAFF_HEAL));

    for (i = 0; i < (int)ARRAY_COUNT(flags); i++)
    {
        gActiveUnit->state = flags[i];
        TEST_ASSERT_FALSE(SkillCanSelfHeal(gActiveUnit, ITEM_STAFF_HEAL));
    }
}

static void test_selected_caster_during_movement(void)
{
    gActiveUnit->state = US_HIDDEN;
    gBmMapUnit[4][4] = 0;
    TEST_ASSERT_TRUE(SkillCanSelfHeal(gActiveUnit, ITEM_STAFF_MEND));
    gBmMapUnit[4][4] = 2;
    TEST_ASSERT_FALSE(SkillCanSelfHeal(gActiveUnit, ITEM_STAFF_MEND));
    gBmMapUnit[4][4] = 0;
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    TEST_ASSERT_FALSE(SkillCanSelfHeal(gActiveUnit, ITEM_STAFF_MEND));
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    TEST_ASSERT_FALSE(SkillCanSelfHeal(gActiveUnit, ITEM_STAFF_MEND));
    gBmSt.gameStateBits = 0;
    gActiveUnitId = 2;
    TEST_ASSERT_FALSE(SkillCanSelfHeal(gActiveUnit, ITEM_STAFF_MEND));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_only_healing_staves_can_target_the_holder);
    RUN_TEST(test_injury_and_deployment_boundaries);
    RUN_TEST(test_selected_caster_during_movement);
    return UNITY_END();
}
