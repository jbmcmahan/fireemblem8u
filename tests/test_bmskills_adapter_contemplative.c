#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

void setUp(void)
{
    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, US_HIDDEN);
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 20, 20, 0);
}

void tearDown(void) {}

static void test_wait_catalog_defines_only_eirikas_defense_bonus(void)
{
    TEST_ASSERT_EQUAL_INT(8, SKILL_CONTEMPLATIVE);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_WAIT_DEFENSE, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(SKILL_CONTEMPLATIVE, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(2, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT));
    SkillOnUnitWait(&sUnits[1]);
    TEST_ASSERT_EQUAL_UINT32(0, sUnits[1].state);
    sUnits[1].state |= US_WAIT_DEFENSE;
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitDefenseBonus(&sUnits[1]));
}

static void test_wait_sets_only_one_flag_and_battle_copies_can_read_it(void)
{
    struct Unit expected = sUnits[2];
    struct BattleUnit preview = {0};

    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitDefenseBonus(&sUnits[2]));
    SkillOnUnitWait(&sUnits[2]);
    SkillOnUnitWait(&sUnits[2]);
    expected.state |= US_WAIT_DEFENSE;
    TEST_ASSERT_EQUAL_MEMORY(&expected, &sUnits[2], sizeof(expected));
    preview.unit = expected;
    preview.unit.state = US_WAIT_DEFENSE | US_UNSELECTABLE | US_HAS_MOVED;
    TEST_ASSERT_EQUAL_INT(2, SkillUnitWaitDefenseBonus(&preview.unit));
    TEST_ASSERT_EQUAL_INT(2, SkillUnitWaitDefenseBonus(&preview.unit));
    TEST_ASSERT_EQUAL_MEMORY(&expected, &sUnits[2], sizeof(expected));
    TEST_ASSERT_EQUAL_HEX32(US_WAIT_DEFENSE | US_UNSELECTABLE | US_HAS_MOVED, preview.unit.state);
}

static void test_canto_and_ineligible_units_cannot_activate_the_bonus(void)
{
    static const u32 flags[] = { US_CANTOING, US_DEAD, US_NOT_DEPLOYED, US_BIT16, US_RESCUED };
    struct Unit copy = sUnits[2];
    unsigned i;

    SkillOnUnitWait(NULL);
    SkillOnUnitWait(&copy);
    TEST_ASSERT_EQUAL_HEX32(US_HIDDEN, copy.state);
    for (i = 0; i < ARRAY_COUNT(flags); i++)
    {
        sUnits[2].state = flags[i];
        SkillOnUnitWait(&sUnits[2]);
        TEST_ASSERT_EQUAL_HEX32(flags[i], sUnits[2].state);
    }
    sUnits[2].state = 0;
    sUnits[2].pClassData = NULL;
    SkillOnUnitWait(&sUnits[2]);
    TEST_ASSERT_EQUAL_UINT32(0, sUnits[2].state);
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitDefenseBonus(NULL));
}

static void test_non_map_contexts_neither_activate_nor_read_wait_defense(void)
{
    static const u8 modes[] = { BM_FLAG_LINKARENA, BM_FLAG_PREPSCREEN };
    unsigned i;

    for (i = 0; i < ARRAY_COUNT(modes); i++)
    {
        gBmSt.gameStateBits = modes[i];
        sUnits[2].state = US_HIDDEN;
        SkillOnUnitWait(&sUnits[2]);
        TEST_ASSERT_EQUAL_HEX32(US_HIDDEN, sUnits[2].state);
        sUnits[2].state |= US_WAIT_DEFENSE;
        TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitDefenseBonus(&sUnits[2]));
    }
}

static void test_unsigned_enemy_index_and_expiry_while_rescued(void)
{
    SetupUnit(0x82, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 16, 16, 0);
    SkillOnUnitWait(&sUnits[0x82]);
    TEST_ASSERT_EQUAL_INT(2, SkillUnitWaitDefenseBonus(&sUnits[0x82]));
    sUnits[0x82].state |= US_RESCUED | US_HIDDEN;
    SkillExpireWaitDefense(&sUnits[0x82]);
    TEST_ASSERT_EQUAL_HEX32(US_RESCUED | US_HIDDEN, sUnits[0x82].state);
    sUnits[0x82].state &= ~US_RESCUED;
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitDefenseBonus(&sUnits[0x82]));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_wait_catalog_defines_only_eirikas_defense_bonus);
    RUN_TEST(test_wait_sets_only_one_flag_and_battle_copies_can_read_it);
    RUN_TEST(test_canto_and_ineligible_units_cannot_activate_the_bonus);
    RUN_TEST(test_non_map_contexts_neither_activate_nor_read_wait_defense);
    RUN_TEST(test_unsigned_enemy_index_and_expiry_while_rescued);
    return UNITY_END();
}
