#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

void setUp(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 5, 20, 20, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 3, 5, 16, 16, 0);
    SetupUnit(3, CHARACTER_VANESSA, CLASS_PEGASUS_KNIGHT, 3, 4, 16, 16, 0);
    SetupUnit(0x81, CHARACTER_LYON, CLASS_MAGE, 5, 5, 20, 20, 0);
    sCharacterData[2].attributes = CA_FEMALE;
    sClassData[3].attributes = CA_FEMALE;
}

void tearDown(void) {}

static void CheckGuards(int blueX, int blueBonus, int redBonus)
{
    struct BattleUnit blue = {0};
    struct BattleUnit red = {0};
    struct BattleUnit expectedBlue;
    struct BattleUnit expectedRed;

    blue.unit = sUnits[1];
    blue.unit.xPos = blueX;
    red.unit = sUnits[0x81];
    blue.battleDefense = 12;
    red.battleDefense = 6;
    expectedBlue = blue;
    expectedRed = red;
    expectedBlue.battleDefense += blueBonus;
    expectedRed.battleDefense += redBonus;

    ApplySkillPairGuards(&blue, &red);
    TEST_ASSERT_EQUAL_MEMORY(&expectedBlue, &blue, sizeof(blue));
    TEST_ASSERT_EQUAL_MEMORY(&expectedRed, &red, sizeof(red));
    blue.battleDefense = 12;
    red.battleDefense = 6;
    ApplySkillPairGuards(&red, &blue);
    TEST_ASSERT_EQUAL_MEMORY(&expectedBlue, &blue, sizeof(blue));
    TEST_ASSERT_EQUAL_MEMORY(&expectedRed, &red, sizeof(red));
}

static void test_catalog_grants_seth_the_configured_pair_guard(void)
{
    TEST_ASSERT_EQUAL_INT(9, SKILL_ADMIRATION);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_PAIR_GUARD_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_SETH, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_ADMIRATION, sSkillPairGuardEffects[0].skillId);
    TEST_ASSERT_EQUAL_INT(2, sSkillPairGuardEffects[0].range);
    TEST_ASSERT_EQUAL_INT(2, sSkillPairGuardEffects[0].reduction);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairGuards(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT, sSkillPairGuardEffects, SKILL_CATALOG_PAIR_GUARD_COUNT));
}

static void test_multiple_pairs_apply_once_and_require_the_skill(void)
{
    CheckGuards(4, 2, 0);
    SetupUnit(4, CHARACTER_NEIMI, CLASS_ARCHER_F, 2, 5, 16, 16, US_UNSELECTABLE);
    sCharacterData[4].attributes = CA_FEMALE;
    CheckGuards(4, 2, 0);
    sCharacterData[1].number = CHARACTER_FRANZ;
    CheckGuards(4, 0, 0);
}

static void test_forecast_uses_projected_position_without_changing_live_units_or_map(void)
{
    u8 map[MAP_H][MAP_W];
    struct Unit before[4];

    sMapRows[5][4] = 0;
    sUnits[1].xPos = 7;
    sUnits[1].state = US_HIDDEN;
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
    memcpy(map, sMapRows, sizeof(map));
    memcpy(before, sUnits, sizeof(before));
    CheckGuards(7, 0, 0);
    CheckGuards(4, 2, 0);
    CheckGuards(7, 0, 0);
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
    TEST_ASSERT_EQUAL_MEMORY(before, sUnits, sizeof(before));
}

static void test_ineligible_allies_fail_and_a_dropped_ally_can_participate(void)
{
    static const u32 excluded[] = { US_DEAD, US_RESCUED | US_HIDDEN, US_NOT_DEPLOYED, US_BIT16 };
    unsigned i;

    for (i = 0; i < ARRAY_COUNT(excluded); i++)
    {
        sUnits[3].state = excluded[i];
        CheckGuards(4, 0, 0);
    }
    sUnits[3].state = US_UNSELECTABLE;
    CheckGuards(4, 2, 0);
    sUnits[3].curHP = 0;
    CheckGuards(4, 0, 0);
    sUnits[3].curHP = 16;
    sClassData[3].attributes = 0;
    CheckGuards(4, 0, 0);
}

static void test_empty_stale_and_different_faction_tiles_do_not_supply_allies(void)
{
    sMapRows[4][3] = 0;
    CheckGuards(4, 0, 0);
    sMapRows[4][3] = 3;
    sUnits[3].xPos = 2;
    sUnits[3].yPos = 5;
    CheckGuards(4, 0, 0);
    sUnitAllocated[3] = 0;
    SetupUnit(0x41, CHARACTER_VANESSA, CLASS_PEGASUS_KNIGHT, 3, 4, 16, 16, 0);
    sClassData[0x41].attributes = CA_FEMALE;
    CheckGuards(4, 0, 0);
}

static void test_real_fog_hidden_red_allies_count_but_traps_and_empty_slots_do_not(void)
{
    sCharacterData[0x81].number = CHARACTER_SETH;
    SetupUnit(0x82, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 5, 16, 16, US_BIT9);
    SetupUnit(0x83, CHARACTER_VANESSA, CLASS_PEGASUS_KNIGHT, 6, 4, 16, 16, US_BIT9);
    sCharacterData[0x82].attributes = CA_FEMALE;
    sClassData[0x83].attributes = CA_FEMALE;
    gPlaySt.chapterVisionRange = 3;
    sMapRows[5][6] = sMapRows[4][6] = 0;
    sHiddenRows[5][6] = HIDDEN_BIT_UNIT;
    sHiddenRows[4][6] = HIDDEN_BIT_TRAP;
    CheckGuards(4, 2, 0);
    sHiddenRows[4][6] |= HIDDEN_BIT_UNIT;
    CheckGuards(4, 2, 2);
    sUnitAllocated[0x83] = 0;
    CheckGuards(4, 2, 0);
}

static void test_invalid_combatants_and_link_arena_skip_both_sides(void)
{
    struct BattleUnit holder = {0};

    holder.unit = sUnits[1];
    ApplySkillPairGuards(&holder, NULL);
    ApplySkillPairGuards(&holder, &holder);
    TEST_ASSERT_EQUAL_INT(0, holder.battleDefense);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    CheckGuards(4, 0, 0);
    gBmSt.gameStateBits = 0;
    sUnits[0x81].state = US_DEAD;
    CheckGuards(4, 0, 0);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_catalog_grants_seth_the_configured_pair_guard);
    RUN_TEST(test_multiple_pairs_apply_once_and_require_the_skill);
    RUN_TEST(test_forecast_uses_projected_position_without_changing_live_units_or_map);
    RUN_TEST(test_ineligible_allies_fail_and_a_dropped_ally_can_participate);
    RUN_TEST(test_empty_stale_and_different_faction_tiles_do_not_supply_allies);
    RUN_TEST(test_real_fog_hidden_red_allies_count_but_traps_and_empty_slots_do_not);
    RUN_TEST(test_invalid_combatants_and_link_arena_skip_both_sides);
    return UNITY_END();
}
