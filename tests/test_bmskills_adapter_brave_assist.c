#include "unity.h"
#include "constants/characters.h"
#include "bmchain.h"
#include <string.h>

#include "../src/bmskills.c"
#define GetUnitMaxHp FixtureGetUnitMaxHp
#include "fixtures/skill_adapter.h"
#undef GetUnitMaxHp

#define IRON_SWORD (0x1800 | ITEM_SWORD_IRON)
#define REAL (BATTLE_CONFIG_MAPCOMBAT | BATTLE_CONFIG_REAL)
#define SIM (BATTLE_CONFIG_MAPCOMBAT | BATTLE_CONFIG_SIMULATE)

static struct BattleUnit sActor, sTarget;
static int sRolls;
static int sBonusHp;

int GetUnitMaxHp(struct Unit * unit)
{
    return FixtureGetUnitMaxHp(unit) + sBonusHp;
}

int GetUnitEquippedWeaponSlot(struct Unit * unit)
{
    return unit->items[0] ? 0 : -1;
}

int GetItemUses(int item)
{
    return item >> 8;
}

int GetItemAttributes(int item)
{
    return item == IRON_SWORD ? IA_WEAPON : 0;
}

s8 CanUnitUseWeaponNow(struct Unit * unit, int item)
{
    return unit && item == IRON_SWORD;
}

s8 IsItemCoveringRange(int item, int distance)
{
    return item == IRON_SWORD && distance == 1;
}

static s8 Roll(int threshold)
{
    TEST_ASSERT_EQUAL_INT(80, threshold);
    return ++sRolls == 1;
}

void setUp(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 6, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 60, 60, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 60, 60, 0);
    sUnits[1].items[0] = IRON_SWORD;
    memset(&sActor, 0, sizeof(sActor));
    memset(&sTarget, 0, sizeof(sTarget));
    sActor.unit = sUnits[2];
    sTarget.unit = sUnits[130];
    sActor.weapon = sActor.weaponBefore = sTarget.weapon = sTarget.weaponBefore = IRON_SWORD;
    sActor.weaponAttributes = sTarget.weaponAttributes = IA_WEAPON;
    sActor.canCounter = sTarget.canCounter = TRUE;
    sRolls = 0;
    sBonusHp = 0;
}

void tearDown(void)
{
}

static void test_effective_hp_and_class_grant(void)
{
    struct Unit * helper = &sUnits[1];
    struct Unit copy = *helper;

    TEST_ASSERT_EQUAL_INT(40, SKILL_BRAVE_ASSIST);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SkillUnitBraveAssistBonus(helper));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitBraveAssistBonus(NULL));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitBraveAssistBonus(&copy));
    sBonusHp = 1;
    TEST_ASSERT_EQUAL_INT(0, SkillUnitBraveAssistBonus(helper));
    helper->curHP++;
    sCharacterData[1].number = CHARACTER_FRANZ;
    TEST_ASSERT_EQUAL_INT(1, SkillUnitBraveAssistBonus(helper));
    sClassData[1].number = CLASS_CAVALIER;
    TEST_ASSERT_EQUAL_INT(0, SkillUnitBraveAssistBonus(helper));
}

static void test_full_helper_adds_one_consecutive_strike_in_both_modes(void)
{
    struct ChainAttackPlan real, sim;
    struct Unit before = sUnits[1];

    BuildChainAttackPlan(&real, &sActor, &sTarget, REAL, FALSE);
    BuildChainAttackPlan(&sim, &sActor, &sTarget, SIM, FALSE);
    TEST_ASSERT_EQUAL_MEMORY(&real, &sim, sizeof(real));
    TEST_ASSERT_EQUAL_MEMORY(&before, &sUnits[1], sizeof(before));
    TEST_ASSERT_EQUAL_INT(2, real.count);
    TEST_ASSERT_EQUAL_INT(1, real.helpers[0]);
    TEST_ASSERT_EQUAL_INT(1, real.helpers[1]);
    TEST_ASSERT_EQUAL_INT(0, real.helpers[2]);
    TEST_ASSERT_EQUAL_INT(6, real.damage);

    sUnits[1].curHP--;
    BuildChainAttackPlan(&real, &sActor, &sTarget, REAL, FALSE);
    TEST_ASSERT_EQUAL_INT(1, real.count);
    TEST_ASSERT_EQUAL_INT(0, real.helpers[1]);
}

static void test_full_hp_never_bypasses_helper_eligibility(void)
{
    struct ChainAttackPlan plan;

    sUnits[1].state = US_UNSELECTABLE;
    BuildChainAttackPlan(&plan, &sActor, &sTarget, REAL, FALSE);
    TEST_ASSERT_EQUAL_INT(2, plan.count);
    sUnits[1].statusIndex = UNIT_STATUS_SLEEP;
    BuildChainAttackPlan(&plan, &sActor, &sTarget, REAL, FALSE);
    TEST_ASSERT_EQUAL_INT(0, plan.count);
    sUnits[1].statusIndex = 0;
    BuildChainAttackPlan(&plan, &sActor, &sTarget, REAL, TRUE);
    TEST_ASSERT_EQUAL_INT(0, plan.count);
    BuildChainAttackPlan(&plan, &sActor, &sTarget, SIM | BATTLE_CONFIG_ARENA, FALSE);
    TEST_ASSERT_EQUAL_INT(0, plan.count);
    sUnits[1].items[0] = 0;
    BuildChainAttackPlan(&plan, &sActor, &sTarget, REAL, FALSE);
    TEST_ASSERT_EQUAL_INT(0, plan.count);
}

static void test_earlier_helpers_get_priority_within_battle_hit_capacity(void)
{
    struct ChainAttackPlan plan;
    const u8 expected[] = { 1, 1, 3, 4, 4 };

    SetupUnit(3, CHARACTER_FRANZ, CLASS_PALADIN, 5, 4, 29, 30, 0);
    SetupUnit(4, CHARACTER_GILLIAM, CLASS_PALADIN, 5, 6, 30, 30, 0);
    sUnits[3].items[0] = sUnits[4].items[0] = IRON_SWORD;
    sTarget.canCounter = FALSE;
    BuildChainAttackPlan(&plan, &sActor, &sTarget, REAL, FALSE);
    TEST_ASSERT_EQUAL_INT(5, plan.count);
    TEST_ASSERT_EQUAL_MEMORY(expected, plan.helpers, 5);
    sTarget.canCounter = TRUE;
    BuildChainAttackPlan(&plan, &sActor, &sTarget, REAL, FALSE);
    TEST_ASSERT_EQUAL_INT(4, plan.count);
    TEST_ASSERT_EQUAL_MEMORY(expected, plan.helpers, 4);
    TEST_ASSERT_EQUAL_INT(0, plan.helpers[4]);

    sActor.battleSpeed = BATTLE_FOLLOWUP_SPEED_THRESHOLD;
    sActor.weaponAttributes |= IA_BRAVE;
    BuildChainAttackPlan(&plan, &sActor, &sTarget, REAL, FALSE);
    TEST_ASSERT_EQUAL_INT(1, plan.count);
    TEST_ASSERT_EQUAL_INT(1, plan.helpers[0]);
    sTarget.weaponAttributes |= IA_BRAVE;
    BuildChainAttackPlan(&plan, &sActor, &sTarget, REAL, FALSE);
    TEST_ASSERT_EQUAL_INT(0, plan.count);
}

static void test_real_strikes_roll_separately_and_simulation_does_not_roll(void)
{
    struct ChainAttackPlan plan;
    struct BattleHit hits[3] = {0};
    struct BattleUnit target = sTarget;

    BuildChainAttackPlan(&plan, &sActor, &sTarget, SIM, FALSE);
    TEST_ASSERT_EQUAL_INT(2, ResolveChainAttacks(&plan, &sActor, &target, hits, 2, TRUE, Roll));
    TEST_ASSERT_EQUAL_INT(48, target.unit.curHP);
    TEST_ASSERT_EQUAL_INT(0, sRolls);
    TEST_ASSERT_EQUAL_INT(2, ResolveChainAttacks(&plan, &sActor, &sTarget, hits, 2, FALSE, Roll));
    TEST_ASSERT_EQUAL_INT(54, sTarget.unit.curHP);
    TEST_ASSERT_EQUAL_INT(2, sRolls);
    TEST_ASSERT_EQUAL_INT(BATTLE_HIT_ATTR_CHAIN, hits[0].attributes);
    TEST_ASSERT_EQUAL_INT(BATTLE_HIT_INFO_BEGIN, hits[0].info);
    TEST_ASSERT_EQUAL_INT(BATTLE_HIT_ATTR_CHAIN | BATTLE_HIT_ATTR_MISS, hits[1].attributes);
    TEST_ASSERT_EQUAL_INT(0, hits[1].info);
    TEST_ASSERT_EQUAL_INT(0, hits[1].hpChange);
    TEST_ASSERT_EQUAL_INT(0, hits[2].attributes);
}

static void test_lethal_first_strike_stops_before_second_roll(void)
{
    struct ChainAttackPlan plan;
    struct BattleHit hits[2] = {0};

    sTarget.unit.curHP = sUnits[130].curHP = 4;
    BuildChainAttackPlan(&plan, &sActor, &sTarget, REAL, FALSE);
    TEST_ASSERT_EQUAL_INT(2, plan.count);
    TEST_ASSERT_EQUAL_INT(1, ResolveChainAttacks(&plan, &sActor, &sTarget, hits, 2, FALSE, Roll));
    TEST_ASSERT_EQUAL_INT(1, sRolls);
    TEST_ASSERT_EQUAL_INT(4, hits[0].hpChange);
    TEST_ASSERT_TRUE(hits[0].info & BATTLE_HIT_INFO_KILLS_TARGET);
    TEST_ASSERT_EQUAL_INT(0, hits[1].attributes);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_effective_hp_and_class_grant);
    RUN_TEST(test_full_helper_adds_one_consecutive_strike_in_both_modes);
    RUN_TEST(test_full_hp_never_bypasses_helper_eligibility);
    RUN_TEST(test_earlier_helpers_get_priority_within_battle_hit_capacity);
    RUN_TEST(test_real_strikes_roll_separately_and_simulation_does_not_roll);
    RUN_TEST(test_lethal_first_strike_stops_before_second_roll);
    return UNITY_END();
}
