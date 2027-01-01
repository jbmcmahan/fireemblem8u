#define SOL_TEST_HACK
#include "unity.h"
#include "constants/characters.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit actor;
static struct BattleUnit target;

static struct BattleHit hit;
static int calls;
static int rn;
static int chance;

static s8 Roll(int rate)
{
    calls++;
    chance = rate;
    return rn < rate;
}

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
    actor.weapon = actor.weaponBefore = 0x1800 | ITEM_SWORD_IRON;
    actor.weaponAttributes = IA_WEAPON;
    actor.canCounter = TRUE;
    memset(&hit, 0, sizeof(hit));
    actor.unit.skl = 16;
    actor.unit.pow = 10;
    actor.unit.def = 11;
    calls = chance = 0;
    rn = 15;
}

void tearDown(void)
{
}

static void test_only_recover_actual_damage_and_round_down(void)
{
    TEST_ASSERT_EQUAL_INT(62, SKILL_SOL);
    target.unit.curHP = 7;
    SkillResolveSol(&actor, &target, &hit, 8, Roll);
    TEST_ASSERT_EQUAL_INT(0, calls);
    SkillResolveSol(&actor, &target, &hit, 7, Roll);
    TEST_ASSERT_EQUAL_INT(43, actor.unit.curHP);
    TEST_ASSERT_EQUAL_INT(40, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(7, target.unit.curHP);
    TEST_ASSERT_EQUAL_INT(BATTLE_HIT_ATTR_SOL, hit.attributes);
    TEST_ASSERT_EQUAL_INT(16, chance);
    SkillResolveSol(&actor, &target, &hit, 7, Roll);
    TEST_ASSERT_EQUAL_INT(1, calls);
}

static void test_skill_boundary_and_counter_cap(void)
{
    hit.info = BATTLE_HIT_INFO_RETALIATION;
    hit.attributes = BATTLE_HIT_ATTR_CRIT;
    rn = 16;
    SkillResolveSol(&actor, &target, &hit, 50, Roll);
    TEST_ASSERT_EQUAL_INT(40, actor.unit.curHP);
    rn = 15;
    SkillResolveSol(&actor, &target, &hit, 50, Roll);
    TEST_ASSERT_EQUAL_INT(60, actor.unit.curHP);
    TEST_ASSERT_EQUAL_INT(BATTLE_HIT_ATTR_SOL | BATTLE_HIT_ATTR_CRIT, hit.attributes);
    hit.attributes = 0;
    SkillResolveSol(&actor, &target, &hit, 50, Roll);
    TEST_ASSERT_EQUAL_INT(2, calls);
}

static void test_no_roll_if_no_healing_or_invalid(void)
{
    SkillResolveSol(&actor, &target, &hit, 1, Roll);
    SkillResolveSol(&actor, &target, &hit, 0, Roll);
    hit.attributes = BATTLE_HIT_ATTR_DEVIL;
    SkillResolveSol(&actor, &target, &hit, 12, Roll);
    hit.attributes = BATTLE_HIT_ATTR_CHAIN;
    SkillResolveSol(&actor, &target, &hit, 12, Roll);
    hit.attributes = BATTLE_HIT_ATTR_MISS;
    SkillResolveSol(&actor, &target, &hit, 12, Roll);
    hit.attributes = 0;
    sClassData[2].number = CLASS_PALADIN;
    SkillResolveSol(&actor, &target, &hit, 12, Roll);
    TEST_ASSERT_EQUAL_INT(40, actor.unit.curHP);
    TEST_ASSERT_EQUAL_INT(0, calls);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_only_recover_actual_damage_and_round_down);
    RUN_TEST(test_skill_boundary_and_counter_cap);
    RUN_TEST(test_no_roll_if_no_healing_or_invalid);
    return UNITY_END();
}
