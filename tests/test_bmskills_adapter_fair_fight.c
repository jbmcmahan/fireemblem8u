#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit UnitAt(int id, short hit, u16 weapon, s8 canCounter)
{
    struct BattleUnit bu = {0};

    bu.unit = sUnits[id];
    bu.weapon = weapon;
    bu.canCounter = canCounter;
    bu.battleHitRate = hit;
    bu.battleAvoidRate = 25;
    bu.battleCritRate = 6;
    bu.battleAttack = 10;
    bu.battleDefense = 3;
    bu.hpInitial = bu.unit.curHP;
    return bu;
}

static void CheckUnchangedExceptHit(const struct BattleUnit * bu, short hit)
{
    TEST_ASSERT_EQUAL_INT(hit, bu->battleHitRate);
    TEST_ASSERT_EQUAL_INT(25, bu->battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(6, bu->battleCritRate);
    TEST_ASSERT_EQUAL_INT(10, bu->battleAttack);
    TEST_ASSERT_EQUAL_INT(3, bu->battleDefense);
}

void setUp(void)
{
    ResetWorld();
    SkillHistoryReset();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 5, 20, 20, 0);
    SetupUnit(0x83, CHARACTER_EIRIKA, CLASS_MAGE, 5, 6, 16, 16, 0);
    SetupUnit(0x84, CHARACTER_FRANZ, CLASS_EIRIKA_LORD, 5, 7, 20, 20, 0);
}

void tearDown(void) {}

static void test_catalog_grants_only_eirika_by_character(void)
{
    TEST_ASSERT_EQUAL_INT(15, SKILL_FAIR_FIGHT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_INITIATOR_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_FAIR_FIGHT, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_INITIATOR_COUNTER_HIT, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(15, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairGuards(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT, NULL, 0));
}

static void test_holder_initiating_against_counterable_defender_bonuses_both(void)
{
    struct BattleUnit holder = UnitAt(2, 128, 1, 1);
    struct BattleUnit foe = UnitAt(0x82, 62, 2, 1);

    ApplySkillFairFight(&holder, &foe);
    CheckUnchangedExceptHit(&holder, 143);
    CheckUnchangedExceptHit(&foe, 77);
    TEST_ASSERT_EQUAL_INT(1, foe.canCounter);
    TEST_ASSERT_EQUAL_INT(2, foe.weapon);
}

static void test_defending_holder_gives_neither_bonus(void)
{
    struct BattleUnit foe = UnitAt(0x82, 62, 2, 1);
    struct BattleUnit holder = UnitAt(2, 128, 1, 1);

    ApplySkillFairFight(&foe, &holder);
    CheckUnchangedExceptHit(&foe, 62);
    CheckUnchangedExceptHit(&holder, 128);
}

static void test_non_holder_initiator_gives_no_bonus(void)
{
    struct BattleUnit actor = UnitAt(1, 80, 1, 1);
    struct BattleUnit foe = UnitAt(0x82, 80, 2, 1);

    ApplySkillFairFight(&actor, &foe);
    CheckUnchangedExceptHit(&actor, 80);
    CheckUnchangedExceptHit(&foe, 80);
}

static void test_red_initiator_holder_bonuses_both(void)
{
    struct BattleUnit holder = UnitAt(0x82, 62, 2, 1);
    struct BattleUnit foe = UnitAt(1, 80, 1, 1);

    sCharacterData[0x82].number = CHARACTER_EIRIKA;
    ApplySkillFairFight(&holder, &foe);
    CheckUnchangedExceptHit(&holder, 77);
    CheckUnchangedExceptHit(&foe, 95);
}

static void test_two_holders_apply_one_bonus_per_side(void)
{
    struct BattleUnit first = UnitAt(2, 80, 1, 1);
    struct BattleUnit second = UnitAt(0x83, 80, 2, 1);

    ApplySkillFairFight(&first, &second);
    CheckUnchangedExceptHit(&first, 95);
    CheckUnchangedExceptHit(&second, 95);
}

static void test_class_alone_does_not_grant_in_character_catalog(void)
{
    struct BattleUnit actor = UnitAt(0x84, 80, 1, 1);
    struct BattleUnit foe = UnitAt(0x82, 80, 2, 1);

    ApplySkillFairFight(&actor, &foe);
    CheckUnchangedExceptHit(&actor, 80);
    CheckUnchangedExceptHit(&foe, 80);
}

static void test_no_counter_with_weapon_gives_no_bonus(void)
{
    struct BattleUnit holder = UnitAt(2, 128, 1, 1);
    struct BattleUnit foe = UnitAt(0x82, 62, 2, 0);

    ApplySkillFairFight(&holder, &foe);
    CheckUnchangedExceptHit(&holder, 128);
    CheckUnchangedExceptHit(&foe, 62);
}

static void test_missing_weapon_gives_no_bonus(void)
{
    struct BattleUnit holder = UnitAt(2, 128, 1, 1);
    struct BattleUnit foe = UnitAt(0x82, 62, 0, 1);

    ApplySkillFairFight(&holder, &foe);
    CheckUnchangedExceptHit(&holder, 128);
    CheckUnchangedExceptHit(&foe, 62);
}

static void test_lethal_opener_still_qualifies_before_strikes(void)
{
    struct BattleUnit holder = UnitAt(2, 128, 1, 1);
    struct BattleUnit foe = UnitAt(0x82, 62, 2, 1);

    holder.battleAttack = 99;
    foe.unit.curHP = 1;
    ApplySkillFairFight(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(143, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(99, holder.battleAttack);
    CheckUnchangedExceptHit(&foe, 77);
}

static void test_raw_hit_can_start_at_zero_or_exceed_100(void)
{
    struct BattleUnit holder = UnitAt(2, 130, 1, 1);
    struct BattleUnit foe = UnitAt(0x82, 130, 2, 1);

    ApplySkillFairFight(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(145, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(145, foe.battleHitRate);

    holder = UnitAt(2, 0, 1, 1);
    foe = UnitAt(0x82, 0, 2, 1);
    ApplySkillFairFight(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(15, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(15, foe.battleHitRate);
}

static void test_invalid_self_and_unavailable_combatants_are_safe(void)
{
    struct BattleUnit holder = UnitAt(2, 80, 1, 1);
    struct BattleUnit foe = UnitAt(0x82, 80, 2, 1);

    ApplySkillFairFight(NULL, &foe);
    ApplySkillFairFight(&holder, NULL);
    ApplySkillFairFight(&holder, &holder);
    TEST_ASSERT_EQUAL_INT(80, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(80, foe.battleHitRate);

    foe.unit.state = US_DEAD;
    ApplySkillFairFight(&holder, &foe);
    foe.unit.state = US_RESCUED;
    ApplySkillFairFight(&holder, &foe);
    foe.unit.state = US_NOT_DEPLOYED;
    ApplySkillFairFight(&holder, &foe);
    foe.unit.state = US_BIT16;
    ApplySkillFairFight(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(80, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(80, foe.battleHitRate);

    foe.unit.state = 0;
    foe.unit.pClassData = NULL;
    ApplySkillFairFight(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(80, foe.battleHitRate);

    foe.unit = sUnits[0x82];
    foe.unit.index = (s8)0x80;
    ApplySkillFairFight(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(80, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(80, foe.battleHitRate);
}

static void test_zero_hp_combatant_gives_no_bonus(void)
{
    sUnits[2].curHP = 0;
    struct BattleUnit holder = UnitAt(2, 80, 1, 1);
    struct BattleUnit foe = UnitAt(0x82, 80, 2, 1);

    ApplySkillFairFight(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(80, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(80, foe.battleHitRate);
}

static void test_selected_and_acted_units_still_qualify(void)
{
    struct BattleUnit holder = UnitAt(2, 80, 1, 1);
    struct BattleUnit foe = UnitAt(0x82, 80, 2, 1);

    holder.unit.state = US_HIDDEN | US_UNSELECTABLE | US_HAS_MOVED;
    foe.unit.state = US_UNSELECTABLE | US_HAS_MOVED;
    ApplySkillFairFight(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(95, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(95, foe.battleHitRate);
}

static void test_link_arena_is_excluded(void)
{
    struct BattleUnit holder = UnitAt(2, 80, 1, 1);
    struct BattleUnit foe = UnitAt(0x82, 80, 2, 1);

    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    ApplySkillFairFight(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(80, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(80, foe.battleHitRate);
}

static void test_repeat_fresh_forecasts_are_identical(void)
{
    int i;

    for (i = 0; i < 3; i++)
    {
        struct BattleUnit holder = UnitAt(2, 80, 1, 1);
        struct BattleUnit foe = UnitAt(0x82, 80, 2, 1);

        ApplySkillFairFight(&holder, &foe);
        TEST_ASSERT_EQUAL_INT(95, holder.battleHitRate);
        TEST_ASSERT_EQUAL_INT(95, foe.battleHitRate);
        TEST_ASSERT_FALSE(SkillHistoryMatches(2, 0x82));
    }
    TEST_ASSERT_EQUAL_INT(16, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(20, sUnits[0x82].curHP);
}

static void test_initiator_avoid_effect_stays_independent(void)
{
    struct BattleUnit holder = UnitAt(2, 80, 1, 1);
    struct BattleUnit foe = UnitAt(0x82, 80, 2, 1);

    ApplySkillInitiatorEffects(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(25, foe.battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(80, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(80, foe.battleHitRate);
    ApplySkillFairFight(&holder, &foe);
    TEST_ASSERT_EQUAL_INT(95, holder.battleHitRate);
    TEST_ASSERT_EQUAL_INT(95, foe.battleHitRate);
    TEST_ASSERT_EQUAL_INT(25, foe.battleAvoidRate);
}

static void test_duplicate_grants_apply_once_via_helper(void)
{
    static const struct SkillDef defs[] = { { 42, SKILL_EFFECT_INITIATOR_COUNTER_HIT, 15 } };
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 },
        { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 42 },
    };

    TEST_ASSERT_EQUAL_INT(15, SkillInitiatorCounterHitBonus(grants, 2, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillInitiatorCounterHitBonus(grants, 2, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillInitiatorCounterHitBonus(grants, 2, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 0));
    TEST_ASSERT_EQUAL_INT(15, SkillInitiatorCounterHitBonus(grants, 2, defs, 1, CHARACTER_FRANZ, CLASS_EIRIKA_LORD, 1, 1));
    TEST_ASSERT_EQUAL_INT(9, SkillInitiatorCounterHitBonus(grants, 2, (const struct SkillDef[]) { { 42, SKILL_EFFECT_INITIATOR_COUNTER_HIT, 9 } }, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 1));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_catalog_grants_only_eirika_by_character);
    RUN_TEST(test_holder_initiating_against_counterable_defender_bonuses_both);
    RUN_TEST(test_defending_holder_gives_neither_bonus);
    RUN_TEST(test_non_holder_initiator_gives_no_bonus);
    RUN_TEST(test_red_initiator_holder_bonuses_both);
    RUN_TEST(test_two_holders_apply_one_bonus_per_side);
    RUN_TEST(test_class_alone_does_not_grant_in_character_catalog);
    RUN_TEST(test_no_counter_with_weapon_gives_no_bonus);
    RUN_TEST(test_missing_weapon_gives_no_bonus);
    RUN_TEST(test_lethal_opener_still_qualifies_before_strikes);
    RUN_TEST(test_raw_hit_can_start_at_zero_or_exceed_100);
    RUN_TEST(test_invalid_self_and_unavailable_combatants_are_safe);
    RUN_TEST(test_zero_hp_combatant_gives_no_bonus);
    RUN_TEST(test_selected_and_acted_units_still_qualify);
    RUN_TEST(test_link_arena_is_excluded);
    RUN_TEST(test_repeat_fresh_forecasts_are_identical);
    RUN_TEST(test_initiator_avoid_effect_stays_independent);
    RUN_TEST(test_duplicate_grants_apply_once_via_helper);
    return UNITY_END();
}
