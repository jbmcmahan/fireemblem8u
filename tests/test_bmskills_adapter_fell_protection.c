#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit MakeUnit(int id, short attack, short defense)
{
    struct BattleUnit bu = {0};

    bu.unit = sUnits[id];
    bu.battleAttack = attack;
    bu.battleDefense = defense;
    bu.battleHitRate = 80;
    bu.battleAvoidRate = 25;
    bu.battleCritRate = 6;
    bu.hpInitial = bu.unit.curHP;
    bu.canCounter = 1;
    return bu;
}

static void CheckCombatant(const struct BattleUnit * bu, short attack, short defense)
{
    TEST_ASSERT_EQUAL_INT(attack, bu->battleAttack);
    TEST_ASSERT_EQUAL_INT(defense, bu->battleDefense);
    TEST_ASSERT_EQUAL_INT(80, bu->battleHitRate);
    TEST_ASSERT_EQUAL_INT(25, bu->battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(6, bu->battleCritRate);
}

static void CheckOnlyAuraStatsChanged(const struct BattleUnit * before, const struct BattleUnit * after)
{
    struct BattleUnit expected = *before;
    struct BattleUnit actual = *after;

    expected.battleAttack = 0;
    actual.battleAttack = 0;
    expected.battleDefense = 0;
    actual.battleDefense = 0;
    TEST_ASSERT_EQUAL_MEMORY(&expected, &actual, sizeof(expected));
}

static void ApplyAndCheck(int firstId, int secondId, short firstAttack, short firstDefense, short secondAttack, short secondDefense)
{
    struct BattleUnit first = MakeUnit(firstId, 20, 10);
    struct BattleUnit second = MakeUnit(secondId, 20, 10);

    ApplySkillDivinelyInspiring(&first, &second);
    CheckCombatant(&first, firstAttack, firstDefense);
    CheckCombatant(&second, secondAttack, secondDefense);
}

static void SetupBasic(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 5, 20, 20, 0);
}

void setUp(void)
{
    SetupBasic();
}

void tearDown(void) {}

static void test_catalog_grants_only_eirika_by_character(void)
{
    TEST_ASSERT_EQUAL_INT(17, SKILL_FELL_PROTECTION);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_AURA_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_FELL_PROTECTION, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_ADJACENT_AURA, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(0, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_FELL_PROTECTION, sSkillAuraEffects[0].skillId);
    TEST_ASSERT_EQUAL_INT(1, sSkillAuraEffects[0].attackBonus);
    TEST_ASSERT_EQUAL_INT(3, sSkillAuraEffects[0].defenseBonus);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_FELL_PROTECTION, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, SKILL_FELL_PROTECTION));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_FRANZ, CLASS_EIRIKA_LORD, SKILL_FELL_PROTECTION));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairGuardsAndAura(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT, NULL, 0,
        sSkillAuraEffects, SKILL_CATALOG_AURA_COUNT));
}

static void test_adjacent_recipient_gains_in_either_role(void)
{
    ApplyAndCheck(1, 0x82, 21, 13, 20, 10);
    ApplyAndCheck(0x82, 1, 20, 10, 21, 13);
}

static void test_source_alone_and_different_recipient(void)
{
    ApplyAndCheck(2, 0x82, 20, 10, 20, 10);
    sMapRows[4][4] = 0;
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 1, 1, 30, 30, 0);
    SetupUnit(3, CHARACTER_FRANZ, CLASS_CAVALIER, 4, 4, 20, 20, 0);
    ApplyAndCheck(3, 0x82, 21, 13, 20, 10);
}

static void test_diagonal_and_distant_sources_do_not_grant(void)
{
    sMapRows[5][4] = 0;
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 3, 5, 16, 16, 0);
    ApplyAndCheck(1, 0x82, 20, 10, 20, 10);

    SetupBasic();
    sMapRows[5][4] = 0;
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 5, 16, 16, 0);
    ApplyAndCheck(1, 0x82, 20, 10, 20, 10);
}

static void test_repeated_forecasts_and_unrelated_fields_are_unchanged(void)
{
    int i;

    for (i = 0; i < 3; i++)
    {
        struct BattleUnit first = MakeUnit(1, 20, 10);
        struct BattleUnit second = MakeUnit(0x82, 20, 10);
        struct BattleUnit firstBefore = first;
        struct BattleUnit secondBefore = second;

        ApplySkillDivinelyInspiring(&first, &second);
        CheckCombatant(&first, 21, 13);
        CheckCombatant(&second, 20, 10);
        CheckOnlyAuraStatsChanged(&firstBefore, &first);
        CheckOnlyAuraStatsChanged(&secondBefore, &second);
    }
    TEST_ASSERT_EQUAL_INT(30, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(20, sUnits[0x82].curHP);
}

static void test_acted_source_still_grants_aura(void)
{
    sUnits[2].state = US_UNSELECTABLE | US_HAS_MOVED;
    ApplyAndCheck(1, 0x82, 21, 13, 20, 10);
}

static void test_two_adjacent_sources_apply_one_aura(void)
{
    SetupUnit(3, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 3, 4, 16, 16, 0);
    ApplyAndCheck(1, 0x82, 21, 13, 20, 10);
}

static void test_unable_to_counter_still_gets_defense(void)
{
    struct BattleUnit first = MakeUnit(1, 20, 10);
    struct BattleUnit second = MakeUnit(0x82, 20, 10);
    struct BattleUnit firstBefore;
    struct BattleUnit secondBefore;

    first.canCounter = 0;
    firstBefore = first;
    secondBefore = second;
    ApplySkillDivinelyInspiring(&second, &first);
    CheckCombatant(&first, 21, 13);
    CheckCombatant(&second, 20, 10);
    TEST_ASSERT_EQUAL_INT(0, first.canCounter);
    CheckOnlyAuraStatsChanged(&firstBefore, &first);
    CheckOnlyAuraStatsChanged(&secondBefore, &second);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_catalog_grants_only_eirika_by_character);
    RUN_TEST(test_adjacent_recipient_gains_in_either_role);
    RUN_TEST(test_source_alone_and_different_recipient);
    RUN_TEST(test_diagonal_and_distant_sources_do_not_grant);
    RUN_TEST(test_repeated_forecasts_and_unrelated_fields_are_unchanged);
    RUN_TEST(test_acted_source_still_grants_aura);
    RUN_TEST(test_two_adjacent_sources_apply_one_aura);
    RUN_TEST(test_unable_to_counter_still_gets_defense);
    return UNITY_END();
}
