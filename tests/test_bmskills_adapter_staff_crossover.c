#define MIXED_FULL_TEST_HACK

#include "unity.h"
#include "constants/characters.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sCaster;
static u8 sGains[0x100];
static int sRolls;

static s8 Roll(int chance)
{
    sRolls++;
    return 14 < chance;
}

void setUp(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_EIRIKA_LORD, 4, 3, 5, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 4, 10, 30, US_HIDDEN);
    SetupUnit(3, CHARACTER_FRANZ, CLASS_CAVALIER, 4, 5, 8, 30, 0);
    SetupUnit(4, CHARACTER_GILLIAM, CLASS_CAVALIER, 4, 2, 7, 30, 0);
    gActiveUnitId = 2;
    gActiveUnit = &sUnits[2];
    gBmMapUnit[4][4] = 0;
    memset(&sCaster, 0, sizeof(sCaster));
    memset(sGains, 0, sizeof(sGains));
    sRolls = 0;
}

void tearDown(void)
{
}

static void HealCaster(int item, int gain)
{
    sCaster.weapon = sCaster.weaponBefore = gActiveUnit->items[0] = (1 << 8) | item;
    sCaster.canCounter = TRUE;
    sCaster.weaponAttributes = IA_STAFF;
    TEST_ASSERT_TRUE(SkillCanSelfHeal(gActiveUnit, sCaster.weapon));
    sCaster.hpInitial = gActiveUnit->curHP;
    gActiveUnit->curHP += gain;
    sGains[gActiveUnitId] = gain;
    sCaster.unit = *gActiveUnit;
    sCaster.unit.skl = 15;
}

static void test_capped_self_heal_shares_once_then_saves_last_use(void)
{
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    HealCaster(ITEM_STAFF_HEAL, 20);
    TEST_ASSERT_FALSE(SkillCanSelfHeal(gActiveUnit, sCaster.weapon));
    SkillApplyDiffuseHealer(&sCaster, sGains);

    // The mixed fixture shares 60%. Both character and class grants apply once.
    TEST_ASSERT_EQUAL_INT(2, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(17, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(30, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(20, sUnits[3].curHP);
    TEST_ASSERT_EQUAL_INT(7, sUnits[4].curHP);
    TEST_ASSERT_EQUAL_INT(30, sCaster.unit.curHP);
    TEST_ASSERT_EQUAL_INT(10, sCaster.hpInitial);
    TEST_ASSERT_EQUAL_INT(0, sRolls);
    TEST_ASSERT_TRUE(SkillWorldTreeSavesUse(&sCaster, Roll));
    TEST_ASSERT_EQUAL_INT(1, sRolls);
    TEST_ASSERT_EQUAL_INT((1 << 8) | ITEM_STAFF_HEAL, sCaster.unit.items[0]);
}

static void test_fortify_shares_only_frozen_direct_gains(void)
{
    HealCaster(ITEM_STAFF_FORTIFY, 10);
    sUnits[1].curHP += 5;
    sGains[1] = 5;
    SkillApplyDiffuseHealer(&sCaster, sGains);

    // The first holder shares 3 before the caster shares 6.
    TEST_ASSERT_EQUAL_INT(4, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(16, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(23, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(14, sUnits[3].curHP);
    TEST_ASSERT_EQUAL_INT(10, sUnits[4].curHP);
    TEST_ASSERT_EQUAL_INT(23, sCaster.unit.curHP);
    TEST_ASSERT_EQUAL_INT(10, sCaster.hpInitial);
    TEST_ASSERT_EQUAL_INT(10, sGains[2]);
    sCaster.unit.skl = 14;
    TEST_ASSERT_FALSE(SkillWorldTreeSavesUse(&sCaster, Roll));
    TEST_ASSERT_EQUAL_INT(1, sRolls);
}

static void test_unrecorded_or_inconsistent_self_heal_cannot_share(void)
{
    HealCaster(ITEM_STAFF_MEND, 10);
    sGains[2] = 0;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    sGains[2] = 11;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    sCaster.hpInitial = 0;
    sGains[2] = 20;
    SkillApplyDiffuseHealer(&sCaster, sGains);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(0, sRolls);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_capped_self_heal_shares_once_then_saves_last_use);
    RUN_TEST(test_fortify_shares_only_frozen_direct_gains);
    RUN_TEST(test_unrecorded_or_inconsistent_self_heal_cannot_share);
    return UNITY_END();
}
