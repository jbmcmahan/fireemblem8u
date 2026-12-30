#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static void SetupScenario(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 23, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 3, 16, 0);
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
    gActiveUnitMoveOrigin.x = 1;
    gActiveUnitMoveOrigin.y = 1;
}

void setUp(void)
{
    SetupScenario();
}

void tearDown(void) {}

static struct BattleUnit MakeBattleUnit(int depId)
{
    struct BattleUnit bu = {0};

    bu.unit = sUnits[depId];
    bu.hpInitial = bu.unit.curHP;
    return bu;
}

static struct BattleUnit SelfHeal(int depId, u16 item, s32 hpBefore, s32 hpAfter)
{
    struct BattleUnit bu;

    sUnits[depId].curHP = (s8)hpAfter;
    bu = MakeBattleUnit(depId);
    bu.hpInitial = (s8)hpBefore;
    bu.weapon = item;
    SkillOnBattleUnitSelfHeal(&bu);
    return bu;
}

static void test_generosity_catalog_is_standalone_and_valid(void)
{
    TEST_ASSERT_EQUAL_INT(18, SKILL_GENEROSITY);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GENEROSITY, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_SHARED_ITEM_HEAL, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(100, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_SETH, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_GENEROSITY, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT));
}

static void test_generosity_shares_actual_gain_for_all_item_forms(void)
{
    struct BattleUnit bu;

    bu = SelfHeal(1, ITEM_VULNERARY | 0x0300, 13, 23);
    TEST_ASSERT_EQUAL_INT(13, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(2, sAddHpDepIds[0]);
    TEST_ASSERT_EQUAL_INT(10, sAddHpAmounts[0]);
    TEST_ASSERT_EQUAL_UINT32(0, bu.unit.state);
    TEST_ASSERT_EQUAL_UINT32(0, sUnits[1].state);
    TEST_ASSERT_EQUAL_INT(0, sProcStartBlockingCalls);
    TEST_ASSERT_EQUAL_INT(0, sDisplayHandoffCount);

    SetupScenario();
    SelfHeal(1, ITEM_VULNERARY_2 | 0x0200, 13, 23);
    TEST_ASSERT_EQUAL_INT(13, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);

    SetupScenario();
    SelfHeal(1, ITEM_VULNERARY | 0x0100, 13, 23);
    TEST_ASSERT_EQUAL_INT(13, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);

    SetupScenario();
    SelfHeal(1, ITEM_ELIXIR | 0x0300, 13, 30);
    TEST_ASSERT_EQUAL_INT(16, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(13, sAddHpAmounts[0]);

    SetupScenario();
    SelfHeal(1, ITEM_VULNERARY, 29, 30);
    TEST_ASSERT_EQUAL_INT(4, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(1, sAddHpAmounts[0]);

    SetupScenario();
    SelfHeal(1, ITEM_VULNERARY, 13, 13);
    TEST_ASSERT_EQUAL_INT(3, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);
}

static void test_generosity_heals_each_orthogonal_ally_once_and_caps(void)
{
    SetupUnit(3, CHARACTER_FRANZ, CLASS_CAVALIER, 5, 4, 8, 10, US_UNSELECTABLE);
    SetupUnit(4, CHARACTER_SETH, CLASS_PALADIN, 4, 3, 10, 10, 0);
    SetupUnit(5, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 3, 4, 9, 25, 0);
    SetupUnit(6, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 2, 20, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 6, 2, 20, 0);

    SelfHeal(1, ITEM_VULNERARY, 13, 23);

    TEST_ASSERT_EQUAL_INT(13, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(10, sUnits[3].curHP);
    TEST_ASSERT_EQUAL_INT(10, sUnits[4].curHP);
    TEST_ASSERT_EQUAL_INT(19, sUnits[5].curHP);
    TEST_ASSERT_EQUAL_INT(2, sUnits[6].curHP);
    TEST_ASSERT_EQUAL_INT(2, sUnits[0x82].curHP);
    TEST_ASSERT_EQUAL_INT(3, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(0, sProcStartBlockingCalls);
    TEST_ASSERT_EQUAL_INT(0, sDisplayHandoffCount);
}

static void test_generosity_rejects_diagonal_old_and_non_ally_neighbors(void)
{
    SetupScenario();
    sMapRows[5][4] = 0;
    sUnits[2].xPos = 5;
    sUnits[2].yPos = 5;
    sMapRows[5][5] = 2;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(3, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);

    SetupScenario();
    sMapRows[5][4] = 0;
    sUnits[2].xPos = 2;
    sUnits[2].yPos = 1;
    sMapRows[1][2] = 2;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(3, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);

    SetupScenario();
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 5, 3, 16, 0);
    sMapRows[5][4] = 0x82;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(3, sUnits[0x82].curHP);
    TEST_ASSERT_EQUAL_INT(3, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);
}

static void test_generosity_rejects_stale_hidden_and_unavailable_recipients(void)
{
    SetupScenario();
    sUnits[2].xPos = 9;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);

    SetupScenario();
    sUnits[2].state = US_HIDDEN;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);

    SetupScenario();
    sUnits[2].state = US_RESCUED;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);

    SetupScenario();
    sUnits[2].state = US_DEAD;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);

    SetupScenario();
    sUnits[2].state = US_NOT_DEPLOYED;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);

    SetupScenario();
    sUnits[2].pClassData = NULL;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);

    SetupScenario();
    gBmMapUnit = NULL;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);
}

static void test_generosity_fog_and_acted_allies_qualify_but_nonholders_do_not(void)
{
    SetupScenario();
    sUnits[2].state = US_BIT9;
    sMapRows[5][4] = 0;
    sHiddenRows[5][4] = HIDDEN_BIT_UNIT;
    gPlaySt.chapterVisionRange = 3;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(13, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);

    SetupScenario();
    sUnits[2].state = US_BIT9;
    sMapRows[5][4] = 0;
    sHiddenRows[5][4] = HIDDEN_BIT_TRAP;
    gPlaySt.chapterVisionRange = 3;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(3, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);

    SetupScenario();
    sUnits[2].state = US_UNSELECTABLE;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(13, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);

    SetupScenario();
    sCharacterData[1].number = CHARACTER_EIRIKA;
    sClassData[1].number = CLASS_EIRIKA_LORD;
    sCharacterData[2].number = CHARACTER_FRANZ;
    sClassData[2].number = CLASS_CAVALIER;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(3, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);

    SetupScenario();
    gActiveUnit = &sUnits[2];
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(3, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);
}

static void test_generosity_does_not_cascade(void)
{
    SetupScenario();
    SetupUnit(2, CHARACTER_SETH, CLASS_PALADIN, 4, 5, 3, 16, 0);
    SetupUnit(3, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 3, 5, 3, 16, 0);
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(13, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(3, sUnits[3].curHP);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);
}

static void test_generosity_allows_hidden_active_source_at_current_tile(void)
{
    SetupScenario();
    sUnits[1].state = US_HIDDEN;
    sMapRows[4][4] = 0;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(13, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);
}

static void test_generosity_handles_unsigned_and_green_deployments(void)
{
    ResetWorld();
    SetupUnit(0x81, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 23, 30, 0);
    SetupUnit(0x82, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 3, 16, 0);
    gPlaySt.faction = FACTION_RED;
    gActiveUnit = &sUnits[0x81];
    gActiveUnitId = 0x81;
    SelfHeal(0x81, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(13, sUnits[0x82].curHP);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);

    ResetWorld();
    SetupUnit(0x41, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 23, 30, 0);
    SetupUnit(0x42, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 3, 16, 0);
    gPlaySt.faction = FACTION_GREEN;
    gActiveUnit = &sUnits[0x41];
    gActiveUnitId = 0x41;
    SelfHeal(0x41, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(13, sUnits[0x42].curHP);
    TEST_ASSERT_EQUAL_INT(0x42, sAddHpDepIds[0]);
    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);
}

static void test_generosity_rejects_staff_and_non_map_actions(void)
{
    SelfHeal(1, ITEM_STAFF_HEAL, 13, 23);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);

    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);

    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    SelfHeal(1, ITEM_VULNERARY, 13, 23);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(3, sUnits[2].curHP);
}

static void test_generosity_rejects_mismatched_source_positions(void)
{
    struct BattleUnit bu;

    bu = MakeBattleUnit(1);
    bu.hpInitial = 13;
    bu.weapon = ITEM_VULNERARY;
    sMapRows[4][4] = 0;
    sUnits[1].yPos = 6;
    sMapRows[6][4] = 1;
    SkillOnBattleUnitSelfHeal(&bu);
    TEST_ASSERT_EQUAL_INT(3, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_generosity_catalog_is_standalone_and_valid);
    RUN_TEST(test_generosity_shares_actual_gain_for_all_item_forms);
    RUN_TEST(test_generosity_heals_each_orthogonal_ally_once_and_caps);
    RUN_TEST(test_generosity_rejects_diagonal_old_and_non_ally_neighbors);
    RUN_TEST(test_generosity_rejects_stale_hidden_and_unavailable_recipients);
    RUN_TEST(test_generosity_fog_and_acted_allies_qualify_but_nonholders_do_not);
    RUN_TEST(test_generosity_does_not_cascade);
    RUN_TEST(test_generosity_allows_hidden_active_source_at_current_tile);
    RUN_TEST(test_generosity_handles_unsigned_and_green_deployments);
    RUN_TEST(test_generosity_rejects_staff_and_non_map_actions);
    RUN_TEST(test_generosity_rejects_mismatched_source_positions);
    return UNITY_END();
}
