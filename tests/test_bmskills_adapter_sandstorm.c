#define SANDSTORM_TEST_HACK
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

static void test_substitutes_defense_only_for_power(void)
{
    TEST_ASSERT_EQUAL_INT(59, SKILL_SANDSTORM);
    TEST_ASSERT_EQUAL_INT(21, SkillSandstormAttack(&actor, &target, &hit, 15, 19, Roll));
    TEST_ASSERT_EQUAL_INT(16, chance);
    TEST_ASSERT_EQUAL_INT(10, actor.unit.pow);
    TEST_ASSERT_EQUAL_INT(11, actor.unit.def);
    rn = 16;
    TEST_ASSERT_EQUAL_INT(15, SkillSandstormAttack(&actor, &target, &hit, 15, 19, Roll));
    TEST_ASSERT_EQUAL_INT(2, calls);
}

static void test_counter_and_followup_keep_original_map_identity(void)
{
    actor.unit.curHP = 7;
    target.unit.curHP = 22;
    hit.info = BATTLE_HIT_INFO_RETALIATION;
    hit.attributes = BATTLE_HIT_ATTR_FOLLOWUP | BATTLE_HIT_ATTR_CRIT;
    TEST_ASSERT_EQUAL_INT(30, SkillSandstormAttack(&actor, &target, &hit, 24, 8, Roll));
    actor.canCounter = FALSE;
    TEST_ASSERT_EQUAL_INT(24, SkillSandstormAttack(&actor, &target, &hit, 24, 8, Roll));
    TEST_ASSERT_EQUAL_INT(1, calls);
}

static void test_no_roll_when_unavailable_or_no_improvement(void)
{
    TEST_ASSERT_EQUAL_INT(15, SkillSandstormAttack(&actor, &target, &hit, 15, 21, Roll));
    actor.unit.def = 6;
    TEST_ASSERT_EQUAL_INT(15, SkillSandstormAttack(&actor, &target, &hit, 15, 5, Roll));
    actor.unit.def = 12;
    actor.weaponAttributes |= IA_MAGICDAMAGE;
    TEST_ASSERT_EQUAL_INT(15, SkillSandstormAttack(&actor, &target, &hit, 15, 5, Roll));
    actor.weaponAttributes = IA_WEAPON;
    hit.attributes = BATTLE_HIT_ATTR_GREATSHLD;
    TEST_ASSERT_EQUAL_INT(15, SkillSandstormAttack(&actor, &target, &hit, 15, 5, Roll));
    hit.attributes = BATTLE_HIT_ATTR_CHAIN;
    TEST_ASSERT_EQUAL_INT(15, SkillSandstormAttack(&actor, &target, &hit, 15, 5, Roll));
    hit.attributes = 0;
    sClassData[2].number = CLASS_PALADIN;
    TEST_ASSERT_EQUAL_INT(15, SkillSandstormAttack(&actor, &target, &hit, 15, 5, Roll));
    TEST_ASSERT_EQUAL_INT(0, calls);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_substitutes_defense_only_for_power);
    RUN_TEST(test_counter_and_followup_keep_original_map_identity);
    RUN_TEST(test_no_roll_when_unavailable_or_no_improvement);
    return UNITY_END();
}
