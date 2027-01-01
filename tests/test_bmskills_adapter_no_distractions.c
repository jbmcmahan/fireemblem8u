#define NO_DISTRACTIONS_TEST_HACK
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
    actor.weapon = actor.weaponBefore = 0x1800 | ITEM_SWORD_IRON;
    actor.weaponAttributes = IA_WEAPON;
    actor.canCounter = TRUE;
}

void tearDown(void)
{
}

static void test_raw_crit_before_dodge_and_cap(void)
{
    TEST_ASSERT_EQUAL_INT(53, SKILL_NO_DISTRACTIONS);
    actor.battleCritRate = 96;
    ApplySkillNoDistractions(&actor, &target);
    TEST_ASSERT_EQUAL_INT(106, actor.battleCritRate);
    TEST_ASSERT_EQUAL_INT(0, target.battleCritRate);
    TEST_ASSERT_EQUAL_INT(40, sUnits[2].curHP);
}

static void test_disabled_counter_does_not_depend_on_previous_weapon(void)
{
    target.weapon = target.weaponBefore = 0x1800 | ITEM_SWORD_IRON;
    target.canCounter = TRUE;
    ApplySkillNoDistractions(&actor, &target);
    TEST_ASSERT_EQUAL_INT(0, actor.battleCritRate);
    target.weapon = 0;
    target.canCounter = FALSE;
    ApplySkillNoDistractions(&actor, &target);
    TEST_ASSERT_EQUAL_INT(10, actor.battleCritRate);
}

static void test_requires_a_real_opponent_and_a_weapon_on_the_holder(void)
{
    u16 weapon = actor.weapon;
    actor.weapon = 0;
    ApplySkillNoDistractions(&actor, &target);
    actor.weapon = weapon;
    sClassData[2].number = CLASS_PALADIN;
    ApplySkillNoDistractions(&actor, &target);
    sClassData[2].number = CLASS_EIRIKA_LORD;
    gBmMapUnit[5][5] = 0;
    ApplySkillNoDistractions(&actor, &target);
    TEST_ASSERT_EQUAL_INT(0, actor.battleCritRate);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_raw_crit_before_dodge_and_cap);
    RUN_TEST(test_disabled_counter_does_not_depend_on_previous_weapon);
    RUN_TEST(test_requires_a_real_opponent_and_a_weapon_on_the_holder);
    return UNITY_END();
}
