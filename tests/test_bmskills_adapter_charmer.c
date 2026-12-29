#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sHolder;
static struct BattleUnit sFirst;
static struct BattleUnit sSecond;

void setUp(void)
{
    ResetWorld();
    SkillHistoryReset();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 6, 20, 20, 0);
    SetupUnit(0x83, CHARACTER_LYON, CLASS_MAGE, 6, 5, 20, 20, 0);
    memset(&sHolder, 0, sizeof(sHolder));
    memset(&sFirst, 0, sizeof(sFirst));
    sHolder.unit = sUnits[2];
    sFirst.unit = sUnits[0x82];
    sHolder.battleCritRate = 17;
    sFirst.battleCritRate = 25;
    sSecond = sFirst;
    sSecond.unit = sUnits[0x83];
}

void tearDown(void) {}

static void test_catalog_grants_only_eirika_the_repeat_crit_effect(void)
{
    TEST_ASSERT_EQUAL_INT(7, SKILL_CHARMER);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_CRIT_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_CHARMER, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_FOE_CRIT, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(SKILL_COND_RECENT_OPPONENT, sSkillCritEffects[0].conditionKind);
    TEST_ASSERT_EQUAL_INT(-10, sSkillCritEffects[0].rawCritBonus);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT));
    TEST_ASSERT_TRUE(SkillUnitUsesOpponentHistory(&sHolder.unit));
    TEST_ASSERT_FALSE(SkillUnitUsesOpponentHistory(&sFirst.unit));
    TEST_ASSERT_FALSE(SkillUnitUsesOpponentHistory(NULL));
}

static void test_first_actual_fight_records_only_after_applying_penalties(void)
{
    struct BattleUnit expected = sFirst;
    struct BattleUnit holder = sHolder;

    ApplySkillOpponentEffects(&sHolder, &sFirst, FALSE);
    TEST_ASSERT_FALSE(SkillHistoryMatches(2, 0x82));
    ApplySkillOpponentEffects(&sFirst, &sHolder, TRUE);
    TEST_ASSERT_EQUAL_MEMORY(&expected, &sFirst, sizeof(sFirst));
    TEST_ASSERT_TRUE(SkillHistoryMatches(2, 0x82));
    TEST_ASSERT_TRUE(SkillHistoryMatches(0x82, 2));
    ApplySkillOpponentEffects(&sHolder, &sFirst, TRUE);
    expected.battleCritRate = 15;
    TEST_ASSERT_EQUAL_MEMORY(&expected, &sFirst, sizeof(sFirst));
    TEST_ASSERT_EQUAL_MEMORY(&holder, &sHolder, sizeof(sHolder));
    TEST_ASSERT_EQUAL_MEMORY(&sUnits[2], &sHolder.unit, sizeof(sHolder.unit));
    TEST_ASSERT_EQUAL_MEMORY(&sUnits[0x82], &sFirst.unit, sizeof(sFirst.unit));
}

static void test_preview_does_not_replace_history_and_same_character_is_a_different_foe(void)
{
    int i;

    ApplySkillOpponentEffects(&sHolder, &sFirst, TRUE);
    for (i = 0; i < 3; i++)
    {
        struct BattleUnit preview = sFirst;

        ApplySkillOpponentEffects(&sSecond, &sHolder, FALSE);
        TEST_ASSERT_EQUAL_INT(25, sSecond.battleCritRate);
        TEST_ASSERT_FALSE(SkillHistoryMatches(0x83, 2));
        ApplySkillOpponentEffects(&preview, &sHolder, FALSE);
        TEST_ASSERT_EQUAL_INT(15, preview.battleCritRate);
        TEST_ASSERT_TRUE(SkillHistoryMatches(2, 0x82));
    }
    ApplySkillOpponentEffects(&sSecond, &sHolder, TRUE);
    TEST_ASSERT_TRUE(SkillHistoryMatches(2, 0x83));
    ApplySkillOpponentEffects(&sHolder, &sFirst, TRUE);
    TEST_ASSERT_EQUAL_INT(25, sFirst.battleCritRate);
}

static void test_each_holder_uses_its_own_previous_foe(void)
{
    sCharacterData[0x82].number = CHARACTER_EIRIKA;
    ApplySkillOpponentEffects(&sHolder, &sFirst, TRUE);
    ApplySkillOpponentEffects(&sFirst, &sSecond, TRUE);
    ApplySkillOpponentEffects(&sFirst, &sHolder, TRUE);
    TEST_ASSERT_EQUAL_INT(15, sFirst.battleCritRate);
    TEST_ASSERT_EQUAL_INT(17, sHolder.battleCritRate);
    sFirst.battleCritRate = 25;
    sHolder.battleCritRate = 6;
    sFirst.unit.state = US_UNSELECTABLE | US_HIDDEN;
    gActiveUnit = &sUnits[0x83];
    ApplySkillOpponentEffects(&sHolder, &sFirst, FALSE);
    TEST_ASSERT_EQUAL_INT(15, sFirst.battleCritRate);
    TEST_ASSERT_EQUAL_INT(0, sHolder.battleCritRate);
}

static void test_invalid_or_link_fights_never_apply_or_record(void)
{
    SkillHistoryRecord(2, 0x82);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    ApplySkillOpponentEffects(&sHolder, &sFirst, TRUE);
    ApplySkillOpponentEffects(&sHolder, &sSecond, TRUE);
    gBmSt.gameStateBits = 0;
    ApplySkillOpponentEffects(NULL, &sFirst, TRUE);
    ApplySkillOpponentEffects(&sHolder, &sHolder, TRUE);
    sFirst.unit.state = US_RESCUED;
    ApplySkillOpponentEffects(&sHolder, &sFirst, TRUE);
    sSecond.unit.state = US_DEAD;
    ApplySkillOpponentEffects(&sHolder, &sSecond, TRUE);
    sSecond.unit.state = 0;
    sSecond.unit.index = (s8)0x80;
    ApplySkillOpponentEffects(&sHolder, &sSecond, TRUE);
    TEST_ASSERT_TRUE(SkillHistoryMatches(2, 0x82));
    TEST_ASSERT_EQUAL_INT(25, sFirst.battleCritRate);
    TEST_ASSERT_EQUAL_INT(25, sSecond.battleCritRate);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_catalog_grants_only_eirika_the_repeat_crit_effect);
    RUN_TEST(test_first_actual_fight_records_only_after_applying_penalties);
    RUN_TEST(test_preview_does_not_replace_history_and_same_character_is_a_different_foe);
    RUN_TEST(test_each_holder_uses_its_own_previous_foe);
    RUN_TEST(test_invalid_or_link_fights_never_apply_or_record);
    return UNITY_END();
}
