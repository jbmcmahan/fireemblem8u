#define MERCILESS_TEST_HACK
#include "unity.h"
#include "constants/characters.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit actor;
static struct BattleUnit target;

void setUp(void)
{
    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 40, 60, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 60, 60, 0);
    memset(&actor, 0, sizeof(actor));
    memset(&target, 0, sizeof(target));
    actor.unit = sUnits[2];
    target.unit = sUnits[130];
    actor.hpInitial = 40;
    target.hpInitial = 60;
    actor.canCounter = TRUE;
    actor.weapon = actor.weaponBefore = 0x1800 | ITEM_SWORD_IRON;
    actor.weaponAttributes = IA_WEAPON;
    actor.battleAttack = 16;
    target.battleDefense = 5;
}

void tearDown(void)
{
}

static void test_damage_and_advantage_required(void)
{
    TEST_ASSERT_TRUE(SkillBreakEnabled());
    TEST_ASSERT_EQUAL_INT(52, SKILL_MERCILESS);
    TEST_ASSERT_FALSE(SkillTryBreak(&actor, &target, 0, 15));
    TEST_ASSERT_FALSE(SkillTryBreak(&actor, &target, 1, 0));
    TEST_ASSERT_FALSE(SkillTryBreak(&actor, &target, 1, -15));
    ApplySkillMerciless(&actor, &target);
    TEST_ASSERT_EQUAL_INT(16, actor.battleAttack);
    TEST_ASSERT_TRUE(SkillTryBreak(&actor, &target, 1, 15));
    TEST_ASSERT_FALSE(SkillTryBreak(&actor, &target, 1, 15));
    ApplySkillMerciless(&actor, &target);
    TEST_ASSERT_EQUAL_INT(21, actor.battleAttack);
    TEST_ASSERT_FALSE(sUnits[130].state & US_BROKEN);
}

static void test_merciless_zero_odd_and_cap(void)
{
    target.unit.state |= US_BROKEN;
    actor.battleAttack = 4;
    ApplySkillMerciless(&actor, &target);
    TEST_ASSERT_EQUAL_INT(4, actor.battleAttack);
    actor.battleAttack = 6;
    ApplySkillMerciless(&actor, &target);
    TEST_ASSERT_EQUAL_INT(6, actor.battleAttack);
    actor.battleAttack = 121;
    ApplySkillMerciless(&actor, &target);
    TEST_ASSERT_EQUAL_INT(132, actor.battleAttack);
}

static void test_invalid_and_nonholder(void)
{
    SetupUnit(130, CHARACTER_ONEILL, CLASS_GENERAL, 5, 5, 60, 60, 0);
    target.unit = sUnits[130];
    TEST_ASSERT_FALSE(SkillTryBreak(&actor, &target, 1, 15));
    TEST_ASSERT_FALSE(SkillTryBreak(NULL, &target, 1, 15));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitClassBonus(&target.unit, SKILL_EFFECT_MERCILESS));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitClassBonus(NULL, SKILL_EFFECT_MERCILESS));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitClassBonus(&actor.unit, SKILL_EFFECT_COUNT));
    TEST_ASSERT_EQUAL_INT(50, SkillUnitClassBonus(&actor.unit, SKILL_EFFECT_MERCILESS));
    target.unit.state |= US_BROKEN;
    actor.weapon = 0;
    ApplySkillMerciless(&actor, &target);
    TEST_ASSERT_EQUAL_INT(16, actor.battleAttack);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_damage_and_advantage_required);
    RUN_TEST(test_merciless_zero_odd_and_cap);
    RUN_TEST(test_invalid_and_nonholder);
    return UNITY_END();
}
