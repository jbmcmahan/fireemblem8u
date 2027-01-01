#include "unity.h"
#include <string.h>
#include "constants/characters.h"

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct SkillDef sSavedDef;

void setUp(void)
{
    ResetWorld();
    EngageMeterReset();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, US_HIDDEN);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 24, 24, 0);
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    gBmMapUnit[5][4] = 0;
    sSavedDef = sSkillDefs[0];
}

void tearDown(void)
{
    sSkillDefs[0] = sSavedDef;
}

static void test_divine_spirit_selector_grants_by_class_and_preview_is_inert(void)
{
    TEST_ASSERT_TRUE(SkillEngageMeterEnabled());
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_DIVINE_SPIRIT, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_ENGAGE_METER_REDUCTION, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(1, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CLASS, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CLASS_EIRIKA_LORD, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(7, SkillEngageCapacity(gActiveUnit));
    TEST_ASSERT_EQUAL_INT(7, SkillEngageCharge(gActiveUnit));
    TEST_ASSERT_EQUAL_INT(8, SkillEngageCapacity(&sUnits[1]));
    TEST_ASSERT_EQUAL_INT(8, SkillEngageCharge(&sUnits[1]));
    sCharacterData[2].number = CHARACTER_FRANZ;
    TEST_ASSERT_EQUAL_INT(7, SkillEngageCapacity(gActiveUnit));
    sClassData[2].number = CLASS_CAVALIER;
    TEST_ASSERT_EQUAL_INT(8, SkillEngageCapacity(gActiveUnit));
    TEST_ASSERT_EQUAL_INT(0, gEngageMeter[2]);
}

static void test_divine_spirit_disabled_for_invalid_users_or_catalogs(void)
{
    struct Unit copy = *gActiveUnit;
    const u32 blocked[] = { US_DEAD, US_NOT_DEPLOYED, US_RESCUED, US_IN_BALLISTA,
        US_UNSELECTABLE, US_CANTOING };
    unsigned i;

    TEST_ASSERT_EQUAL_INT(0, SkillEngageCapacity(NULL));
    TEST_ASSERT_EQUAL_INT(0, SkillEngageCharge(&copy));
    TEST_ASSERT_EQUAL_INT(0, SkillEngageTurns(&sUnits[130]));
    TEST_ASSERT_FALSE(SkillTryEngage(NULL));
    TEST_ASSERT_FALSE(SkillTryEngage(&copy));
    TEST_ASSERT_FALSE(SkillTryEngage(&sUnits[1]));
    for (i = 0; i < ARRAY_COUNT(blocked); i++)
    {
        gActiveUnit->state = blocked[i];
        TEST_ASSERT_FALSE(SkillTryEngage(gActiveUnit));
    }
    gActiveUnit->state = US_HIDDEN;
    gActiveUnitId = 1;
    TEST_ASSERT_FALSE(SkillTryEngage(gActiveUnit));
    gActiveUnitId = 2;
    gPlaySt.faction = FACTION_RED;
    TEST_ASSERT_FALSE(SkillTryEngage(gActiveUnit));
    gPlaySt.faction = FACTION_BLUE;
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    TEST_ASSERT_FALSE(SkillTryEngage(gActiveUnit));
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    TEST_ASSERT_FALSE(SkillTryEngage(gActiveUnit));
    gBmSt.gameStateBits = 0;
    sSkillDefs[0].bonus = 2;
    TEST_ASSERT_FALSE(SkillEngageMeterEnabled());
    TEST_ASSERT_FALSE(SkillTryEngage(gActiveUnit));
    TEST_ASSERT_EQUAL_INT(0, gEngageMeter[2]);
}

static void test_divine_spirit_spends_once_expires_then_recharges_in_seven_battles(void)
{
    struct BattleUnit actor = {0}, foe = {0};
    int i;

    actor.unit = *gActiveUnit;
    actor.hpInitial = actor.unit.curHP;
    foe.unit = sUnits[130];
    foe.hpInitial = foe.unit.curHP;
    TEST_ASSERT_TRUE(SkillTryEngage(gActiveUnit));
    TEST_ASSERT_FALSE(SkillTryEngage(gActiveUnit));
    TEST_ASSERT_EQUAL_INT(3, SkillEngageTurns(gActiveUnit));
    gPlaySt.faction = FACTION_RED;
    SkillEngageStartPlayerPhase();
    TEST_ASSERT_EQUAL_INT(3, SkillEngageTurns(gActiveUnit));
    gPlaySt.faction = FACTION_BLUE;
    for (i = 3; i > 0; i--)
    {
        SkillEngageAfterCombat(&actor, &foe);
        TEST_ASSERT_EQUAL_INT(i, SkillEngageTurns(gActiveUnit));
        TEST_ASSERT_EQUAL_INT(0, SkillEngageCharge(gActiveUnit));
        SkillEngageStartPlayerPhase();
    }
    for (i = 0; i < 7; i++)
    {
        TEST_ASSERT_EQUAL_INT(i, SkillEngageCharge(gActiveUnit));
        TEST_ASSERT_FALSE(SkillTryEngage(gActiveUnit));
        SkillEngageAfterCombat(&actor, &foe);
    }
    TEST_ASSERT_EQUAL_INT(7, SkillEngageCharge(gActiveUnit));
    TEST_ASSERT_TRUE(SkillTryEngage(gActiveUnit));
    TEST_ASSERT_EQUAL_INT(8, SkillEngageCharge(&sUnits[1]));
}

static void test_ordinary_defender_needs_eight_battles_and_stale_copies_are_inert(void)
{
    struct BattleUnit enemy = {0}, defender = {0};
    int i;

    enemy.unit = sUnits[130];
    enemy.hpInitial = enemy.unit.curHP;
    defender.unit = sUnits[1];
    defender.hpInitial = defender.unit.curHP;
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
    TEST_ASSERT_TRUE(SkillTryEngage(gActiveUnit));
    gActiveUnit->state |= US_RESCUED;
    for (i = 0; i < 3; i++)
        SkillEngageStartPlayerPhase();
    gActiveUnit->state = 0;

    gPlaySt.faction = FACTION_RED;
    defender.hpInitial--;
    SkillEngageAfterCombat(&enemy, &defender);
    defender.hpInitial++;
    defender.unit.curHP = 0;
    SkillEngageAfterCombat(&enemy, &defender);
    defender.unit.curHP = 3;
    SkillEngageAfterCombat(&enemy, &enemy);
    SkillEngageAfterCombat(&enemy, NULL);
    for (i = 0; i < 8; i++)
    {
        TEST_ASSERT_EQUAL_INT(i, SkillEngageCharge(&sUnits[1]));
        SkillEngageAfterCombat(&enemy, &defender);
    }
    TEST_ASSERT_EQUAL_INT(8, SkillEngageCharge(&sUnits[1]));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_divine_spirit_selector_grants_by_class_and_preview_is_inert);
    RUN_TEST(test_divine_spirit_disabled_for_invalid_users_or_catalogs);
    RUN_TEST(test_divine_spirit_spends_once_expires_then_recharges_in_seven_battles);
    RUN_TEST(test_ordinary_defender_needs_eight_battles_and_stale_copies_are_inert);
    return UNITY_END();
}
