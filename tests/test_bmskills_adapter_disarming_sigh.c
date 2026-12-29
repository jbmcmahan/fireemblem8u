#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit UnitAt(int id, short hit)
{
    struct BattleUnit bu = {0};

    bu.unit = sUnits[id];
    bu.battleHitRate = hit;
    bu.battleAvoidRate = 25;
    bu.battleCritRate = 6;
    bu.battleDefense = 3;
    bu.hpInitial = bu.unit.curHP;
    return bu;
}

static void ApplyAndCheck(int firstId, int secondId, short firstHit, short secondHit)
{
    struct BattleUnit first = UnitAt(firstId, 80);
    struct BattleUnit second = UnitAt(secondId, 80);

    ApplySkillDisarmingSigh(&first, &second);
    TEST_ASSERT_EQUAL_INT(firstHit, first.battleHitRate);
    TEST_ASSERT_EQUAL_INT(secondHit, second.battleHitRate);
    TEST_ASSERT_EQUAL_INT(25, first.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(25, second.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(6, first.battleCritRate);
    TEST_ASSERT_EQUAL_INT(6, second.battleCritRate);
    TEST_ASSERT_EQUAL_INT(3, first.battleDefense);
    TEST_ASSERT_EQUAL_INT(3, second.battleDefense);
}

void setUp(void)
{
    ResetWorld();
    SkillHistoryReset();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 5, 20, 20, 0);
    SetupUnit(0x83, CHARACTER_EIRIKA, CLASS_MAGE, 5, 6, 16, 16, 0);
}

void tearDown(void) {}

static void test_catalog_grants_only_eirika_by_character(void)
{
    TEST_ASSERT_EQUAL_INT(11, SKILL_DISARMING_SIGH);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_DISARMING_SIGH, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_MALE_FOE_HIT, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(-20, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairGuards(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT, NULL, 0));
}

static void test_both_roles_reduce_unflagged_foe_only(void)
{
    ApplyAndCheck(2, 0x82, 80, 60);
    ApplyAndCheck(0x82, 2, 60, 80);
    ApplyAndCheck(1, 0x82, 80, 80);
}

static void test_both_holders_reduce_each_other(void)
{
    ApplyAndCheck(2, 0x83, 60, 60);
    sCharacterData[2].attributes = CA_FEMALE;
    ApplyAndCheck(2, 0x83, 80, 60);
    sCharacterData[2].attributes = 0;
    sClassData[0x83].attributes = CA_FEMALE;
    ApplyAndCheck(2, 0x83, 60, 80);
}

static void test_female_flags_on_either_source_block_penalty(void)
{
    sCharacterData[0x82].attributes = CA_FEMALE;
    ApplyAndCheck(2, 0x82, 80, 80);
    sCharacterData[0x82].attributes = 0;
    sClassData[0x82].attributes = CA_FEMALE;
    ApplyAndCheck(2, 0x82, 80, 80);
}

static void test_class_alone_does_not_grant_in_character_catalog(void)
{
    SetupUnit(3, CHARACTER_FRANZ, CLASS_EIRIKA_LORD, 6, 5, 20, 20, 0);
    ApplyAndCheck(3, 0x82, 80, 80);
    ApplyAndCheck(2, 3, 80, 60);
}

static void test_low_and_high_hit_use_raw_floor_zero(void)
{
    struct BattleUnit holder = UnitAt(2, 12);
    struct BattleUnit foe = UnitAt(0x82, 12);

    ApplySkillDisarmingSigh(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(12, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(0, foe.battleHitRate);

    holder = UnitAt(2, 130);
    foe = UnitAt(0x82, 130);
    ApplySkillDisarmingSigh(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(110, foe.battleHitRate);

    holder = UnitAt(2, 30);
    foe = UnitAt(0x82, 30);
    ApplySkillDisarmingSigh(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(10, foe.battleHitRate);
}

static void test_invalid_self_and_unavailable_combatants_are_safe(void)
{
    struct BattleUnit holder = UnitAt(2, 80);
    struct BattleUnit foe = UnitAt(0x82, 80);

    ApplySkillDisarmingSigh(NULL, &foe);
    ApplySkillDisarmingSigh(&holder, NULL);
    ApplySkillDisarmingSigh(&holder, &holder);
    TEST_ASSERT_EQUAL_INT(80, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(80, foe.battleHitRate);

    foe.unit.state = US_DEAD;
    ApplySkillDisarmingSigh(&holder, &foe);
    foe.unit.state = US_RESCUED;
    ApplySkillDisarmingSigh(&holder, &foe);
    foe.unit.state = US_NOT_DEPLOYED;
    ApplySkillDisarmingSigh(&holder, &foe);
    foe.unit.state = US_BIT16;
    ApplySkillDisarmingSigh(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(80, foe.battleHitRate);

    foe.unit.state = 0;
    foe.unit.pClassData = NULL;
    ApplySkillDisarmingSigh(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(80, foe.battleHitRate);

    foe.unit = sUnits[0x82];
    foe.unit.index = (s8)0x80;
    ApplySkillDisarmingSigh(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(80, foe.battleHitRate);
}

static void test_zero_hp_holder_cannot_apply_a_penalty_before_death_is_flagged(void)
{
    sUnits[2].curHP = 0;
    ApplyAndCheck(2, 0x82, 80, 80);
    ApplyAndCheck(0x82, 2, 80, 80);
}

static void test_zero_hp_foe_cannot_receive_a_penalty_before_death_is_flagged(void)
{
    sUnits[0x82].curHP = 0;
    ApplyAndCheck(2, 0x82, 80, 80);
    ApplyAndCheck(0x82, 2, 80, 80);
}

static void test_selected_and_acted_units_still_qualify(void)
{
    struct BattleUnit holder = UnitAt(2, 80);
    struct BattleUnit foe = UnitAt(0x82, 80);

    holder.unit.state = US_HIDDEN | US_UNSELECTABLE | US_HAS_MOVED;
    foe.unit.state = US_UNSELECTABLE | US_HAS_MOVED;
    ApplySkillDisarmingSigh(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(60, foe.battleHitRate);
    TEST_ASSERT_EQUAL_INT(80, holder.battleHitRate);
}

static void test_link_arena_is_excluded(void)
{
    struct BattleUnit holder = UnitAt(2, 80);
    struct BattleUnit foe = UnitAt(0x82, 80);

    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    ApplySkillDisarmingSigh(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(80, foe.battleHitRate);
}

static void test_repeat_previews_are_identical_and_create_no_history(void)
{
    int i;

    for (i = 0; i < 3; i++)
    {
        struct BattleUnit holder = UnitAt(2, 80);
        struct BattleUnit foe = UnitAt(0x82, 80);

        ApplySkillDisarmingSigh(&holder, &foe);
        TEST_ASSERT_EQUAL_INT(60, foe.battleHitRate);
        TEST_ASSERT_EQUAL_INT(80, holder.battleHitRate);
        TEST_ASSERT_FALSE(SkillHistoryMatches(2, 0x82));
    }
    TEST_ASSERT_EQUAL_INT(16, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(20, sUnits[0x82].curHP);
}

static void test_duplicate_grants_apply_once_via_helper(void)
{
    static const struct SkillDef defs[] = { { 42, SKILL_EFFECT_MALE_FOE_HIT, -20 } };
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 },
        { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 42 },
    };

    TEST_ASSERT_EQUAL_INT(60, SkillMaleFoeHit(grants, 2, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 80));
    TEST_ASSERT_EQUAL_INT(80, SkillMaleFoeHit(grants, 2, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 80));
    TEST_ASSERT_EQUAL_INT(60, SkillMaleFoeHit(grants, 2, defs, 1, CHARACTER_FRANZ, CLASS_EIRIKA_LORD, 0, 80));
    TEST_ASSERT_EQUAL_INT(73, SkillMaleFoeHit(grants, 2, (const struct SkillDef[]) { { 42, SKILL_EFFECT_MALE_FOE_HIT, -7 } }, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 80));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_catalog_grants_only_eirika_by_character);
    RUN_TEST(test_both_roles_reduce_unflagged_foe_only);
    RUN_TEST(test_both_holders_reduce_each_other);
    RUN_TEST(test_female_flags_on_either_source_block_penalty);
    RUN_TEST(test_class_alone_does_not_grant_in_character_catalog);
    RUN_TEST(test_low_and_high_hit_use_raw_floor_zero);
    RUN_TEST(test_invalid_self_and_unavailable_combatants_are_safe);
    RUN_TEST(test_zero_hp_holder_cannot_apply_a_penalty_before_death_is_flagged);
    RUN_TEST(test_zero_hp_foe_cannot_receive_a_penalty_before_death_is_flagged);
    RUN_TEST(test_selected_and_acted_units_still_qualify);
    RUN_TEST(test_link_arena_is_excluded);
    RUN_TEST(test_repeat_previews_are_identical_and_create_no_history);
    RUN_TEST(test_duplicate_grants_apply_once_via_helper);
    return UNITY_END();
}
