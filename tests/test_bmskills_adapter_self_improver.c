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

static void test_self_improver_catalog_defines_only_eirikas_strength_bonus(void)
{
    TEST_ASSERT_EQUAL_INT(29, SKILL_SELF_IMPROVER);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_WAIT_STRENGTH, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(SKILL_SELF_IMPROVER, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(2, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT));
    SkillOnUnitWait(&sUnits[1]);
    TEST_ASSERT_EQUAL_UINT32(0, sUnits[1].state);
    sUnits[1].state |= US_WAIT_DEFENSE;
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitStrengthBonus(&sUnits[1]));
}

static void test_wait_sets_only_one_flag_and_battle_copies_can_read_it(void)
{
    // Artificial RAM fixture: a copied BattleUnit unit may carry
    // US_UNSELECTABLE or US_HAS_MOVED; the marker is still readable.
    struct Unit expected;
    struct BattleUnit preview = {0};
    struct BattleUnit before;

    memcpy(&expected, &sUnits[2], sizeof(expected));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitStrengthBonus(&sUnits[2]));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitDefenseBonus(&sUnits[2]));
    SkillOnUnitWait(&sUnits[2]);
    SkillOnUnitWait(&sUnits[2]);
    expected.state |= US_WAIT_DEFENSE;
    TEST_ASSERT_EQUAL_MEMORY(&expected, &sUnits[2], sizeof(expected));
    TEST_ASSERT_EQUAL_INT(2, SkillUnitWaitStrengthBonus(&sUnits[2]));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitDefenseBonus(&sUnits[2]));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitResistanceBonus(&sUnits[2]));
    preview.unit = expected;
    preview.unit.state = US_WAIT_DEFENSE | US_UNSELECTABLE | US_HAS_MOVED;
    memcpy(&before, &preview, sizeof(before));
    TEST_ASSERT_EQUAL_INT(2, SkillUnitWaitStrengthBonus(&preview.unit));
    TEST_ASSERT_EQUAL_INT(2, SkillUnitWaitStrengthBonus(&preview.unit));
    TEST_ASSERT_EQUAL_MEMORY(&expected, &sUnits[2], sizeof(expected));
    TEST_ASSERT_EQUAL_MEMORY(&before, &preview, sizeof(before));
}

static void test_only_map_deployments_can_activate_or_read_self_improver(void)
{
    static const u8 invalid[] = { 0x40, 0x80, 0xB3, FACTION_PURPLE + 1, 0xFF };
    unsigned i;

    for (i = 0; i < ARRAY_COUNT(invalid); i++)
    {
        struct Unit * unit = &sUnits[invalid[i]];

        SetupUnit(invalid[i], CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
        SkillOnUnitWait(unit);
        TEST_ASSERT_EQUAL_UINT32(0, unit->state);
        unit->state |= US_WAIT_DEFENSE;
        TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitStrengthBonus(unit));
    }
}

static void test_marked_copy_requires_the_same_eligible_live_holder(void)
{
    struct Unit copy;

    SkillOnUnitWait(&sUnits[2]);
    copy = sUnits[2];
    copy.index = 1;
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitStrengthBonus(&copy));
    copy = sUnits[2];
    copy.pClassData = sUnits[1].pClassData;
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitStrengthBonus(&copy));

    copy = sUnits[2];
    sUnits[2].state |= US_RESCUED;
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitStrengthBonus(&copy));
    sUnits[2].state &= ~US_RESCUED;
    sUnits[2].curHP = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitStrengthBonus(&copy));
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
    sUnits[2].curHP = 0;
    SkillOnUnitWait(&sUnits[2]);
    TEST_ASSERT_EQUAL_UINT32(0, sUnits[2].state);
    sUnits[2].curHP = 16;
    sUnits[2].pClassData = NULL;
    SkillOnUnitWait(&sUnits[2]);
    TEST_ASSERT_EQUAL_UINT32(0, sUnits[2].state);
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitStrengthBonus(NULL));
}

static void test_non_map_contexts_neither_activate_nor_read_wait_strength(void)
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
        TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitStrengthBonus(&sUnits[2]));
    }
}

static void test_unsigned_enemy_index_and_expiry_while_rescued(void)
{
    SetupUnit(0x82, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 16, 16, 0);
    SkillOnUnitWait(&sUnits[0x82]);
    TEST_ASSERT_EQUAL_INT(2, SkillUnitWaitStrengthBonus(&sUnits[0x82]));
    sUnits[0x82].state |= US_RESCUED | US_HIDDEN;
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitStrengthBonus(&sUnits[0x82]));
    SkillExpireWaitDefense(&sUnits[0x82]);
    TEST_ASSERT_EQUAL_HEX32(US_RESCUED | US_HIDDEN, sUnits[0x82].state);
    sUnits[0x82].state &= ~US_RESCUED;
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitStrengthBonus(&sUnits[0x82]));
    // A refreshed action can Wait again after expiry.
    SkillOnUnitWait(&sUnits[0x82]);
    TEST_ASSERT_EQUAL_INT(2, SkillUnitWaitStrengthBonus(&sUnits[0x82]));
}

static void test_marker_alone_grants_no_stats_and_unrelated_bits_preserved(void)
{
    struct Unit expected;

    memcpy(&expected, &sUnits[2], sizeof(expected));
    expected.state |= US_ENERGIZED | US_GET_BEHIND_ME | US_WAIT_DEFENSE;
    sUnits[2].state = US_ENERGIZED | US_GET_BEHIND_ME | US_HIDDEN;
    SkillOnUnitWait(&sUnits[2]);
    TEST_ASSERT_EQUAL_MEMORY(&expected, &sUnits[2], sizeof(expected));
    TEST_ASSERT_EQUAL_INT(2, SkillUnitWaitStrengthBonus(&sUnits[2]));
    SkillExpireWaitDefense(&sUnits[2]);
    expected.state = US_ENERGIZED | US_GET_BEHIND_ME | US_HIDDEN;
    TEST_ASSERT_EQUAL_MEMORY(&expected, &sUnits[2], sizeof(expected));
}

static void test_strength_affects_physical_weapons_only(void)
{
    struct BattleUnit bu = {0};

    SkillOnUnitWait(&sUnits[2]);
    bu.unit = sUnits[2];
    bu.weapon = 0x100 | ITEM_SWORD_IRON;
    bu.weaponAttributes = IA_WEAPON;
    TEST_ASSERT_EQUAL_INT(2, SkillBattleUnitWaitStrengthBonus(&bu, TRUE));
    TEST_ASSERT_EQUAL_INT(2, SkillBattleUnitWaitStrengthBonus(&bu, FALSE));

    bu.weapon = 0x100 | ITEM_SWORD_LIGHTBRAND;
    TEST_ASSERT_EQUAL_INT(2, SkillBattleUnitWaitStrengthBonus(&bu, FALSE));
    bu.weaponAttributes = IA_WEAPON | IA_MAGICDAMAGE;
    TEST_ASSERT_EQUAL_INT(2, SkillBattleUnitWaitStrengthBonus(&bu, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillBattleUnitWaitStrengthBonus(&bu, FALSE));
    bu.weapon = 0x100 | ITEM_SWORD_RUNESWORD;
    TEST_ASSERT_EQUAL_INT(0, SkillBattleUnitWaitStrengthBonus(&bu, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillBattleUnitWaitStrengthBonus(&bu, FALSE));
    bu.weapon = 0x100 | ITEM_ANIMA_FIRE;
    bu.weaponAttributes = IA_WEAPON | IA_MAGIC;
    TEST_ASSERT_EQUAL_INT(0, SkillBattleUnitWaitStrengthBonus(&bu, FALSE));
    bu.weapon = 0x100 | ITEM_STAFF_HEAL;
    bu.weaponAttributes = IA_STAFF;
    TEST_ASSERT_EQUAL_INT(0, SkillBattleUnitWaitStrengthBonus(&bu, FALSE));
    bu.weapon = 0x100 | ITEM_MONSTER_STONE;
    bu.weaponAttributes = IA_WEAPON;
    TEST_ASSERT_EQUAL_INT(0, SkillBattleUnitWaitStrengthBonus(&bu, FALSE));
    bu.weapon = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillBattleUnitWaitStrengthBonus(&bu, FALSE));
    bu.weapon = 0x100 | ITEM_SWORD_IRON;
    bu.unit.state |= US_IN_BALLISTA;
    TEST_ASSERT_EQUAL_INT(0, SkillBattleUnitWaitStrengthBonus(&bu, FALSE));
    TEST_ASSERT_EQUAL_INT(0, SkillBattleUnitWaitStrengthBonus(NULL, FALSE));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_self_improver_catalog_defines_only_eirikas_strength_bonus);
    RUN_TEST(test_wait_sets_only_one_flag_and_battle_copies_can_read_it);
    RUN_TEST(test_only_map_deployments_can_activate_or_read_self_improver);
    RUN_TEST(test_marked_copy_requires_the_same_eligible_live_holder);
    RUN_TEST(test_canto_and_ineligible_units_cannot_activate_the_bonus);
    RUN_TEST(test_non_map_contexts_neither_activate_nor_read_wait_strength);
    RUN_TEST(test_unsigned_enemy_index_and_expiry_while_rescued);
    RUN_TEST(test_marker_alone_grants_no_stats_and_unrelated_bits_preserved);
    RUN_TEST(test_strength_affects_physical_weapons_only);
    return UNITY_END();
}
